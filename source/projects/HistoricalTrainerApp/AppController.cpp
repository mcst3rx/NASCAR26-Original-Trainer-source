#include "AppController.h"
#include <algorithm>
#include <cstring>
#include <limits>
#include <cctype>
namespace app {
using namespace historical;
AppController::AppController(ProcessMemory& m,Scheduler& s,Behavior b,ViewCallbacks v):memory(m),scheduler(s),behavior(b),view(std::move(v)),core(std::make_unique<Trainer>(*this)){}
AppController::~AppController(){cancelScan=true;scheduler.cancelAndJoin();}
void AppController::initializeView(){core->initializeUiDefaultsAndHotkeys();core->allHotkeys=true;}
void AppController::connect(){
    if(current!=State::Disconnected && current!=State::Stopped && current!=State::Faulted)return;
    if(!sites.empty() || !caves.empty()){
        if(!stop()){errors.report(ErrorCode::PartialRestore,"Restore is incomplete. Retry Disconnect before a new session.",true);return;}
    }
    cancelScan=true;scheduler.cancelAndJoin();scans=0;memory.close();openedPid=0;
    core=std::make_unique<Trainer>(*this);core->allHotkeys=true;core->mute=true;
    cancelScan=false;current=State::Waiting;
    guarded([this]{core->updateIteration();},{TaskKind::Update,0});
}
void AppController::refreshState(){
    if(current==State::Faulted || current==State::Stopping || current==State::Stopped)return;
    current=scans?State::Initializing:(core->processGate&&core->moduleGate?State::Ready:State::Waiting);
}
void AppController::guarded(Done fn,Context origin){
    if(behavior==Behavior::SafeIntegration && (current==State::Stopped || current==State::Stopping || current==State::Faulted))return;
    if(behavior==Behavior::SafeIntegration && origin.kind==TaskKind::Update && scans){
        // SAFE_INTEGRATION: keep writes/state mutation off a concurrently scanning
        // session. Deferred update does not change any core delay constant.
        scheduler.after(15,[this,fn,origin]{guarded(fn,origin);});return;
    }
    Context previous=context;context=origin;
    try{fn();context=previous;refreshState();}
    catch(const Failure& e){
        context=previous;errors.report(e.code,e.what(),e.code!=ErrorCode::InvalidNumber);
        if(e.code==ErrorCode::InvalidNumber){
            if(origin.option)core->busy.at(origin.option-1)=false;
            if(origin.kind==TaskKind::Update)scheduler.after(core->processGate?1000:500,[this]{guarded([this]{core->updateIteration();},{TaskKind::Update,0});});
        }else{
            cancelScan=true;scheduler.cancelAndJoin();scans=0;restoreProtections();current=State::Faulted;
            // Preserve journal and allocations for explicit retryable restoration.
            if(behavior==Behavior::SafeIntegration){bool cleaned=stop();(void)cleaned;current=State::Faulted;}
        }
    }catch(const std::exception& e){
        context=previous;errors.report(ErrorCode::Internal,e.what(),true);
        cancelScan=true;scheduler.cancelAndJoin();scans=0;restoreProtections();current=State::Faulted;
        if(behavior==Behavior::SafeIntegration){bool cleaned=stop();(void)cleaned;current=State::Faulted;}
    }
}
void AppController::dispatch(unsigned number){
    if(number<1 || number>19)return;
    if(behavior==Behavior::SafeIntegration && scans){errors.report(ErrorCode::Busy,"Initialization is pending; wait before another action.");return;}
    // UI clicks and WM_HOTKEY both enter the historical dispatcher, including
    // its busy/gate checks. No direct feature-memory implementation is used.
    guarded([this,number]{if(number>=14 && number<=17)inspectCapturedPointer();core->wndProc(0x312,number-1);},{TaskKind::Option,number});
}
void AppController::hotkeyMessage(std::int64_t id){
    if(id>=0 && id<19)dispatch(static_cast<unsigned>(id)+1);
    else guarded([this,id]{core->wndProc(0x312,id);},{TaskKind::Option,0});
}
void AppController::checkScanCancelled(){if(cancelScan.load())throw Failure(ErrorCode::Cancelled,"Scan cancelled at the integration boundary.");}
SystemInfo AppController::systemInfo(){checkScanCancelled();return memory.systemInfo();}
bool AppController::query(Address h,Address at,Region& out){checkScanCancelled();return memory.query(h,at,out);}
Address AppController::allocate(Address h,Address at,std::uint32_t size,std::uint32_t kind,std::uint32_t protection){
    Address result=memory.allocate(h,at,size,kind,protection);if(result)caves[result]={size,-1,0};return result;
}
bool AppController::free(Address h,Address at,Address size,std::uint32_t kind){
    if(behavior==Behavior::SafeIntegration){
        if(at==1)return true; // SAFE_INTEGRATION: known prerequisite sentinel, not allocation.
        for(const auto& pair:sites)if(pair.second.allocation==at && !pair.second.restored){errors.report(ErrorCode::PartialRestore,"Retaining a code cave because its source detour was not restored.",true);return false;}
        if(caves.find(at)==caves.end())return true; // idempotent release adapter
    }
    bool ok=memory.release(h,at,size,kind);if(ok)caves.erase(at);
    else errors.report(ErrorCode::PartialRestore,"VirtualFreeEx failed; allocation remains recorded.",true);
    return ok;
}
bool AppController::read(Address h,Address at,std::uint8_t* data,std::size_t size){
    std::size_t count=0;bool ok=memory.read(h,at,data,size,count)&&count==size;
    if(!ok && behavior==Behavior::SafeIntegration)throw Failure(ErrorCode::ReadFailed,"Memory read failed; integration will not interpret it as an inactive flag.");
    return ok;
}
bool AppController::protect(Address h,Address at,unsigned size,std::uint32_t value,std::uint32_t& old){
    if(behavior==Behavior::SafeIntegration){
        Region region{};
        if(!memory.query(h,at,region)||at<region.base||at-region.base>region.size||size>region.size-(at-region.base)){
            errors.report(ErrorCode::ProtectionFailed,"Protection span crosses an unavailable/differently protected region; no uniform-protection assumption made.",true);
            if(!restoring)throw Failure(ErrorCode::ProtectionFailed,"Protection span cannot be preserved exactly by this adapter.");return false;
        }
    }
    bool ok=memory.protect(h,at,size,value,old);
    if(behavior==Behavior::SafeIntegration){
        if(!ok){errors.report(ErrorCode::ProtectionFailed,"VirtualProtectEx failed.",true);if(!restoring)throw Failure(ErrorCode::ProtectionFailed,"Protection change failed; operation stopped.");return false;}
        auto previous=protections.find(at);
        if(previous!=protections.end() && value==previous->second.original)protections.erase(previous);
        else if(previous==protections.end())protections.emplace(at,Protection{size,old});
    }
    return ok;
}
void AppController::restoreProtections(){
    for(auto it=protections.begin();it!=protections.end();){
        std::uint32_t unused=0;
        if(memory.protect(core->processHandle,it->first,it->second.size,it->second.original,unused))it=protections.erase(it);
        else{errors.report(ErrorCode::ProtectionFailed,"Could not restore an earlier page protection.",true);++it;}
    }
}
bool AppController::protectedWrite(Address h,Address at,const Bytes& bytes){
    int slot=-1;std::string location="unclassified";
    for(int n:RestoreOrder)if(core->S[n]&&core->S[n]==at){slot=n;location="source";break;}
    for(const auto& pair:caves)if(at>=pair.first&&at-pair.first<pair.second.size){slot=pair.second.slot;location="cave+"+std::to_string(at-pair.first);break;}
    if(slot<0)for(const auto& hook:Hooks)if(core->T[hook.slot]>1&&at>=core->T[hook.slot]&&at-core->T[hook.slot]<0x1000){slot=hook.slot;location="T+"+std::to_string(at-core->T[hook.slot]);break;}
    memory.auditContext(std::string(restoring?"shutdown":context.kind==TaskKind::Update?"update":"option")+"="+std::to_string(context.option)+" slot="+std::to_string(slot)+" "+location);
    Region region{};
    if(bytes.empty()||!memory.query(h,at,region)||at<region.base||at-region.base>region.size||bytes.size()>region.size-(at-region.base))return false;
    std::uint32_t previous=0,ignored=0;
    if(!memory.protect(h,at,bytes.size(),0x40,previous))return false;
    std::size_t count=0;bool written=memory.write(h,at,bytes,count)&&count==bytes.size();
    bool flushed=memory.flush(h,at,bytes.size());
    bool restoredProtection=memory.protect(h,at,bytes.size(),previous,ignored);
    if(!restoredProtection)protections[at]={static_cast<unsigned>(bytes.size()),previous};
    if(!written || !flushed || !restoredProtection)return false;
    Bytes verify(bytes.size());count=0;
    return memory.read(h,at,verify.data(),verify.size(),count)&&count==bytes.size()&&verify==bytes;
}
const Hook* AppController::identifyCave(const Bytes& bytes)const{
    for(const auto& hook:Hooks){
        if(bytes.size()!=hook.instructions.size()+5)continue;
        bool same=true;
        for(std::size_t i=0;i<hook.instructions.size();++i){if(hook.slot==10 && i>=4 && i<=10)continue;if(bytes[i]!=hook.instructions[i]){same=false;break;}}
        if(same)return &hook;
    }return nullptr;
}
void AppController::noteSite(Address at,const Bytes& bytes,bool raw){
    for(int slot:RestoreOrder){
        if(!core->S.at(slot) || core->S.at(slot)!=at)continue;
        if(sites.find(at)!=sites.end())return;
        Bytes original=slot==12?PrerequisiteRestore12:slot==13?PrerequisiteRestore13:hookFor(slot).restore;
        Address allocation=0;
        if(raw){
            auto it=std::find_if(caves.begin(),caves.end(),[at](const auto& entry){return entry.second.source==at;});
            if(it==caves.end())throw Failure(ErrorCode::PartialInstall,"Source detour has no validated code cave.");
            allocation=it->first;
            if(bytes.size()!=original.size() || bytes[0]!=0xe9 || !rel32Fits(at+5,allocation))throw Failure(ErrorCode::Rel32Range,"Source jump is out of rel32 range or has an invalid width.");
        }
        Bytes before(original.size());std::size_t count=0;
        if(!memory.read(core->processHandle,at,before.data(),before.size(),count)||count!=before.size())throw Failure(ErrorCode::ReadFailed,"Cannot read original instruction bytes before installation.");
        if(before!=original)throw Failure(ErrorCode::OriginalBytesMismatch,"Current bytes do not match the recovered restore bytes; installation declined.");
        sites.emplace(at,Site{slot,at,allocation,before,false});return;
    }
}
bool AppController::write(Address h,Address at,const Bytes& bytes,bool raw){
    if(behavior==Behavior::Historical){std::size_t count=0;return memory.write(h,at,bytes,count);}
    if(restoring){
        bool ok=protectedWrite(h,at,bytes);
        auto site=sites.find(at);if(ok && site!=sites.end() && bytes==site->second.original)site->second.restored=true;
        if(!ok)errors.report(ErrorCode::PartialRestore,"Restore write/protection/verification failed; journal retained.",true);
        return ok;
    }
    if(!memory.alive(h))throw Failure(ErrorCode::ProcessExited,"Game process exited before a write.");
    if(at<0x10000)throw Failure(raw?ErrorCode::AllocationFailed:ErrorCode::WriteFailed,"No valid allocation/address; write declined.");
    auto cave=caves.find(at);
    if(raw && cave!=caves.end()){
        const Hook* hook=identifyCave(bytes);
        if(!hook || bytes.size()>cave->second.size)throw Failure(ErrorCode::PartialInstall,"Code cave bytes do not match a frozen instruction template.");
        Address source=core->S.at(hook->slot);
        if(!rel32Fits(source+5,at)||!rel32Fits(at+bytes.size(),source+hook->extraNops+5))throw Failure(ErrorCode::Rel32Range,"Code cave is outside signed rel32 reach; historical wrapped jump was not installed.");
        cave->second.slot=hook->slot;cave->second.source=source;
    }else noteSite(at,bytes,raw);
    if(!protectedWrite(h,at,bytes))throw Failure(raw?ErrorCode::PartialInstall:ErrorCode::WriteFailed,"Write/protection/flush/read-back failed; restoring recorded source sites.");
    return true;
}
Bytes AppController::readScanBuffer(Address h,Address at,Address size){
    checkScanCancelled();
    // Explicit SAFE_INTEGRATION allocation bound; no dangerous signed narrowing.
    if(size>256ULL*1024*1024)throw Failure(ErrorCode::ScanSize,"Scan region exceeds the documented 256 MiB integration limit.");
    Bytes data(static_cast<std::size_t>(size));std::size_t count=0;
    bool ok=memory.read(h,at,data.data(),data.size(),count);
    if(!ok && count==0)throw Failure(ErrorCode::ReadFailed,"Executable scan region could not be read.");
    data.resize(count);checkScanCancelled();return data;
}
std::vector<Process> AppController::processes(){
    if(behavior==Behavior::SafeIntegration && core->processHandle && !memory.alive(core->processHandle))throw Failure(ErrorCode::ProcessExited,"Game process exited. Disconnect cleanup completed; reconnect for a fresh session.");
    auto list=memory.processes();
    if(behavior==Behavior::SafeIntegration && openedPid>0){
        for(const auto& process:list)if(processNameEqualsComparison1(process.name,"NASCAR25_Steam-Win64-Shipping")&&process.id!=openedPid)throw Failure(ErrorCode::GameRestart,"Target PID changed; restore the old session and reconnect explicitly.");
    }
    return list;
}
bool AppController::processNameEqualsComparison1(const std::string& a,const std::string& b){
    if(a.size()!=b.size())return false;
    for(std::size_t i=0;i<a.size();++i)if(std::tolower(static_cast<unsigned char>(a[i]))!=std::tolower(static_cast<unsigned char>(b[i])))return false;
    return true; // fixed ASCII target; general CurrentCulture comparison not claimed
}
bool AppController::processResponding(int pid){return memory.responding(pid);}
Address AppController::openProcess(std::uint32_t access,bool inherit,int pid){auto handle=memory.open(access,inherit,pid);if(handle)openedPid=pid;return handle;}
void AppController::setDebugPrivilege(unsigned attribute){if(!memory.debugPrivilege(attribute))errors.report(ErrorCode::OpenFailed,"SeDebugPrivilege request failed; no elevation or alternate access is attempted.");}
bool AppController::isWow64(Address h,bool& value){return memory.wow64(h,value);}
Module AppController::firstModule(int pid){auto module=memory.module(pid);if(!module.base || module.size<=0)throw Failure(ErrorCode::ModuleNotFound,"Target module was not found or has invalid bounds.");return module;}
void AppController::processOpenError(int){throw Failure(ErrorCode::OpenFailed,"Process open failed or target is unresponsive. Reconnect creates a fresh adapter session.");}
void AppController::runScan(std::function<std::vector<Address>()> work,ScanDone complete){
    ++scans;current=State::Initializing;Context origin=context;
    scheduler.submit(std::move(work),[this,complete,origin](std::vector<Address> result){
        if(scans)--scans;
        if(result.size()>1)errors.report(ErrorCode::MultipleMatches,"Multiple AOB matches: using the lowest address, as recovered.");
        guarded([complete,result=std::move(result)]()mutable{complete(std::move(result));},origin);
    },[this,origin](std::exception_ptr error){if(scans)--scans;guarded([error]{std::rethrow_exception(error);},origin);});
}
std::vector<Address> AppController::parallelScanRegions(std::vector<std::function<std::vector<Address>()>> jobs){
    std::atomic<std::size_t> index{0};std::vector<std::future<std::vector<Address>>> workers;
    const std::size_t count=std::min<std::size_t>(4,jobs.size());
    for(std::size_t i=0;i<count;++i)workers.push_back(std::async(std::launch::async,[this,&jobs,&index]{std::vector<Address> result;for(;;){checkScanCancelled();auto n=index.fetch_add(1);if(n>=jobs.size())break;auto part=jobs[n]();result.insert(result.end(),part.begin(),part.end());}return result;}));
    std::vector<Address> result;for(auto& worker:workers){auto part=worker.get();result.insert(result.end(),part.begin(),part.end());}return result;
}
void AppController::delay(unsigned ms,Done complete){Context origin=context;scheduler.after(ms,[this,complete,origin]{guarded(complete,origin);});}
Bytes AppController::numericBytes(const char* kind,const std::optional<std::string>& text){return NumericInputAdapter::bytes(kind,text);}
std::string AppController::scaleFloatText(const std::optional<std::string>& text,float divisor){return NumericInputAdapter::scaled(text,divisor);}
std::optional<std::string> AppController::editorText(unsigned field){auto it=editors.find(field);if(it==editors.end())return {};return it->second;}
void AppController::initializeEditor(unsigned field,const char* text){if(editors.find(field)==editors.end())editors[field]=text;if(view.editor)view.editor(field,editors[field]);}
void AppController::registerHotkey(unsigned id,unsigned modifiers,unsigned key){if(view.hotkey && !view.hotkey(id,modifiers,key))errors.report(ErrorCode::HotkeyConflict,"A default global hotkey is already in use. Its option button remains available.");}
void AppController::optionVisual(unsigned number,std::uint32_t token){visuals.at(number-1)=token==0x100a6;if(view.option)view.option(number,visuals.at(number-1));}
void AppController::playOptionBeep(bool on,bool synchronous){if(view.beep)view.beep(on,synchronous);}
void AppController::resetOptionVisuals(){for(unsigned i=1;i<=19;++i)optionVisual(i,0x100a4);}
void AppController::scanError(int slot,Address,Address,const char*){errors.report(ErrorCode::AobNotFound,"AOB not found for slot "+std::to_string(slot)+"; feature was not initialized.");}
void AppController::inspectCapturedPointer(){
    if(!core->T[9])return;
    Bytes bytes(8);std::size_t count=0;Address pointer=0;
    bool ok=memory.read(core->processHandle,core->T[9]+0x1c,bytes.data(),8,count)&&count==8;
    if(ok)std::memcpy(&pointer,bytes.data(),8);
    Region region{};bool readable=ok && pointer>=0x10000 && memory.query(core->processHandle,pointer,region) && region.state==0x1000 && !(region.protect&(0x100|1));
    if(!readable)errors.report(ErrorCode::StalePointer,"Captured pointer is missing or unreadable. Historical command routing is retained; game-object identity and staleness cannot be proven.");
}
bool AppController::restoreSite(Site& site){
    if(site.restored)return true;
    site.restored=protectedWrite(core->processHandle,site.at,site.original);
    if(!site.restored)errors.report(ErrorCode::PartialRestore,"Source restoration remains incomplete at slot "+std::to_string(site.slot)+".",true);
    return site.restored;
}
bool AppController::stop(){
    if(current==State::Stopped && sites.empty() && caves.empty()){errors.report(ErrorCode::RepeatedShutdown,"Already disconnected; no duplicate writes or frees.");return true;}
    if(behavior==Behavior::Historical){core->shutdown();current=State::Stopped;return true;}
    current=State::Stopping;cancelScan=true;scheduler.cancelAndJoin();scans=0;
    if(core->processHandle && !memory.alive(core->processHandle)){
        sites.clear();caves.clear();protections.clear();memory.close();current=State::Stopped;resetOptionVisuals();return true;
    }
    restoring=true;restoreProtections();
    try{core->shutdown();}catch(const std::exception& e){errors.report(ErrorCode::PartialRestore,e.what(),true);}
    // Failed initialization may never have assigned T. The separate journal
    // still restores those sites in the recovered slot order.
    for(int slot:RestoreOrder)for(auto& pair:sites)if(pair.second.slot==slot)restoreSite(pair.second);
    restoreProtections();
    std::vector<Address> leftover;for(const auto& pair:caves)leftover.push_back(pair.first);
    for(Address at:leftover)(void)free(core->processHandle,at,0,0x8000);
    restoring=false;
    bool clean=caves.empty()&&protections.empty();
    for(const auto& pair:sites)if(!pair.second.restored)clean=false;
    if(clean){sites.clear();memory.close();current=State::Stopped;resetOptionVisuals();}
    else{current=State::Faulted;errors.report(ErrorCode::PartialRestore,"Cleanup incomplete. Keep this window open and retry Disconnect; reachable code caves are retained.",true);}
    return clean;
}
}
