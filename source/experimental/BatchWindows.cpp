#include "Nascar26.h"
#include "WindowsResolver.h"
#include "Batch.h"
#include "VisitPayload.h"
#include "VisitTransaction.h"
#include "Diagnostics.h"
#include "CompleteRead.h"
#include <windows.h>
#include <psapi.h>
#include <tlhelp32.h>
#include <bcrypt.h>
#include <filesystem>
#include <fstream>
#include <vector>
#include <set>
#include <stdexcept>
#include <cstring>
#include <algorithm>
namespace batch {

struct Handle {HANDLE h=nullptr;~Handle(){if(h&&h!=INVALID_HANDLE_VALUE)CloseHandle(h);}Handle()=default;explicit Handle(HANDLE v):h(v){};Handle(const Handle&)=delete;};
static std::uint64_t creation(HANDLE h){FILETIME a{},b{},c{},d{};if(!GetProcessTimes(h,&a,&b,&c,&d))return 0;return(std::uint64_t(a.dwHighDateTime)<<32)|a.dwLowDateTime;}
static std::string hash(const std::wstring& path){
    std::ifstream in(std::filesystem::path(path),std::ios::binary);if(!in)return {};
    BCRYPT_ALG_HANDLE alg=nullptr;BCRYPT_HASH_HANDLE obj=nullptr;DWORD length=0,n=0;std::string answer;
    if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0)return {};
    if(BCryptGetProperty(alg,BCRYPT_OBJECT_LENGTH,reinterpret_cast<PUCHAR>(&length),sizeof length,&n,0)>=0){
        std::vector<unsigned char> space(length),buf(1024*1024);unsigned char digest[32];
        if(BCryptCreateHash(alg,&obj,space.data(),length,nullptr,0,0)>=0){
            bool ok=true;while(in){in.read(reinterpret_cast<char*>(buf.data()),buf.size());auto got=in.gcount();if(got&&BCryptHashData(obj,buf.data(),static_cast<ULONG>(got),0)<0){ok=false;break;}}
            if(ok&&in.eof()&&BCryptFinishHash(obj,digest,32,0)>=0){const char* x="0123456789abcdef";for(auto v:digest){answer+=x[v>>4];answer+=x[v&15];}}
            BCryptDestroyHash(obj);
        }
    }BCryptCloseAlgorithmProvider(alg,0);return answer;
}

class WindowsMemory final:public Memory {
    HANDLE process=nullptr;DWORD pid=0;std::uint64_t born=0,base=0;DWORD size=0;std::wstring path;
    resolve26::Resolver resolver;std::string detectedHash;
    std::mutex journalMutex;
    std::ofstream journal;Target resolvedTarget{};const Target* active=nullptr;std::uint64_t cave=0;Bytes installed,helperInstalled;bool dirty=false,mainDirty=false,helperDirty=false;
    std::vector<std::uint64_t> retained;
    unsigned diagnosticsLogged=0;int lastCommand=-1;DWORD lastReadError=0;SIZE_T lastReadBytes=0;
    void diagnostics(){
        if(!active||!diagnostic(active->id)||!cave)return;
        Bytes data;if(!readAt(cave+0x1100,data,16*128))return;
        for(unsigned i=0;i<16;++i){if(diagnosticsLogged&(1u<<i)||data[i*128]!=1)continue;diagnosticsLogged|=1u<<i;
            Bytes row(data.begin()+i*128,data.begin()+(i+1)*128);
            log("receiver_observed feature="+std::to_string(active->id)+" record="+std::to_string(i)+" schema=diagnostic128 hex="+hex(row)+" gameplay_writes=0");
            std::uint64_t receiver=0;auto offset=active->id<=7||active->id==9?16:active->id<=11?32:24;std::memcpy(&receiver,row.data()+offset,8);
            std::vector<unsigned> fields=active->id<=7||active->id==9?std::vector<unsigned>{0,0x13c0,0x1354,0x1424,0x1ce0,0x1ce4,0x1ce8,0x1cec,0x1cf0,0x1cf4}:active->id<=11?std::vector<unsigned>{0,0x358,0x370,0x388,0x3a0,0x40c}:std::vector<unsigned>{0,0xdc,0xe0,0xe4,0xe8,0xec,0xf0};
            for(auto field:fields){Bytes value;bool valid=receiver>=0x10000&&receiver<=0x7fffffff0000ull&&readAt(receiver+field,value,field?4:8);log("receiver_read feature="+std::to_string(active->id)+" record="+std::to_string(i)+" receiver="+std::to_string(receiver)+" offset="+std::to_string(field)+" valid="+std::to_string(valid)+" value="+(valid?hex(value):"unreadable")+" ownership=UNRESOLVED");}
        }
    }
    void log(const std::string& s){std::lock_guard<std::mutex> lock(journalMutex);SYSTEMTIME t{};GetSystemTime(&t);journal<<t.wYear<<'-'<<t.wMonth<<'-'<<t.wDay<<'T'<<t.wHour<<':'<<t.wMinute<<':'<<t.wSecond<<'.'<<t.wMilliseconds<<"Z pid="<<pid<<" base=0x"<<std::hex<<base<<std::dec<<" "<<s<<'\n';journal.flush();}
    static std::string hex(const Bytes& b){std::string s;const char*x="0123456789abcdef";for(auto v:b){s+=x[v>>4];s+=x[v&15];}return s;}
    bool readAt(std::uint64_t at,Bytes& b,std::size_t n){b.resize(n);SIZE_T got=0;if(!alive())return false;
        const BOOL ok=ReadProcessMemory(process,reinterpret_cast<void*>(at),b.data(),n,&got);const DWORD error=ok?ERROR_SUCCESS:GetLastError();lastReadError=error;lastReadBytes=got;
        if(!ok||got!=n){MEMORY_BASIC_INFORMATION region{};const auto queried=VirtualQueryEx(process,reinterpret_cast<void*>(at),&region,sizeof region);const DWORD queryError=queried?0:GetLastError();
            log("read_failure api=ReadProcessMemory address="+std::to_string(at)+" requested="+std::to_string(n)+" returned="+std::to_string(got)+" error="+std::to_string(error)+" query_bytes="+std::to_string(queried)+" query_error="+std::to_string(queryError)+" region_base="+std::to_string(reinterpret_cast<std::uint64_t>(region.BaseAddress))+" region_size="+std::to_string(region.RegionSize)+" state="+std::to_string(region.State)+" protect="+std::to_string(region.Protect)+" type="+std::to_string(region.Type));return false;}return true;}
    HANDLE writer(){HANDLE h=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|PROCESS_VM_WRITE|PROCESS_VM_OPERATION|SYNCHRONIZE,FALSE,pid);if(h&&creation(h)!=born){CloseHandle(h);return nullptr;}return h;}
    bool put(HANDLE h,std::uint64_t at,const Bytes& b){SIZE_T n=0;Bytes after;return WriteProcessMemory(h,reinterpret_cast<void*>(at),b.data(),b.size(),&n)&&n==b.size()&&readAt(at,after,b.size())&&after==b;}
    bool guard(const Target& t){Bytes b;if(!readAt(base+t.guardRva,b,t.guard.size()))return false;
        // Source must independently match original/owned bytes. Normalize it solely for the surrounding-code guard.
        auto off=static_cast<std::size_t>(t.site-t.guardRva);
        if(off+t.original.size()>b.size())return false;
        std::copy(t.original.begin(),t.original.end(),b.begin()+off);return b==t.guard;
    }
    bool helperGuard(){Bytes b;if(!readAt(base+HelperSite,b,HelperGuard.size()))return false;std::copy(HelperOriginal.begin(),HelperOriginal.end(),b.begin());return b==HelperGuard;}
    std::uint64_t allocateNear(HANDLE h,std::uint64_t at){
        if(retained.size()>=64)return 0;
        const auto lo=(at-0x60000000ull)&~0xffffull,hi=at+0x60000000ull;
        unsigned attempts=0;
        for(auto p=lo;p<hi;){MEMORY_BASIC_INFORMATION m{};if(!VirtualQueryEx(process,reinterpret_cast<void*>(p),&m,sizeof m))return 0;
            auto end=reinterpret_cast<std::uint64_t>(m.BaseAddress)+m.RegionSize;if(end<=p)return 0;
            auto candidate=(p+0xffff)&~0xffffull;
            if(m.State==MEM_FREE&&candidate+0x2000<=end&&candidate+0x2000<hi){
                if(++attempts>128)return 0;
                auto ptr=VirtualAllocEx(h,reinterpret_cast<void*>(candidate),0x2000,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
                if(ptr)return reinterpret_cast<std::uint64_t>(ptr);
            }p=end;
        }return 0;
    }
    static bool appendJump(Bytes& b,std::uint64_t from,std::uint64_t to){
        auto delta=static_cast<std::int64_t>(to)-static_cast<std::int64_t>(from+5);
        if(delta<INT32_MIN||delta>INT32_MAX)return false;
        b.push_back(0xe9);auto d=static_cast<std::int32_t>(delta);auto p=reinterpret_cast<unsigned char*>(&d);b.insert(b.end(),p,p+4);return true;
    }
public:
    WindowsMemory(){wchar_t exe[32768]{};GetModuleFileNameW(nullptr,exe,32768);journal.open(std::filesystem::path(exe).parent_path()/("nascar26-batch-"+std::to_string(GetCurrentProcessId())+".log"),std::ios::app);}
    ~WindowsMemory()override{close();}
    bool alive()const override{return process&&WaitForSingleObject(process,0)==WAIT_TIMEOUT;}
    void close()override{resolver.clear();if(process)CloseHandle(process);process=nullptr;pid=0;base=born=0;active=nullptr;cave=0;dirty=mainDirty=helperDirty=false;installed.clear();helperInstalled.clear();retained.clear();}
    bool verify(std::string& message){
        if(!alive()||GetProcessId(process)!=pid||creation(process)!=born){message="PROCESS IDENTITY LOST";return false;}
        
        HMODULE mod=nullptr;DWORD n=0;MODULEINFO mi{};wchar_t p[32768]{};
        if(!EnumProcessModules(process,&mod,sizeof mod,&n)||!GetModuleInformation(process,mod,&mi,sizeof mi)||!GetModuleFileNameExW(process,mod,p,32768)||_wcsicmp(p,path.c_str())||reinterpret_cast<std::uint64_t>(mi.lpBaseOfDll)!=base||mi.SizeOfImage!=size){message="MODULE IDENTITY MISMATCH";return false;}
        return true;
    }
    bool connect(std::string& message){
        if(visitDirty&&alive()){if(visitUncertain){message="Capture/visit UNKNOWN; explicit cleanup required";return false;}return verify(message);}
        visitDirty=visitUncertain=false;visitPage=visitCallee=0;visitSites_.clear();visitOriginal_.clear();visitInstalled_.clear();
        close();Handle snap(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0));if(snap.h==INVALID_HANDLE_VALUE){message="Process enumeration failed";return false;}
        PROCESSENTRY32W e{};e.dwSize=sizeof e;std::vector<DWORD> ids;BOOL ok=Process32FirstW(snap.h,&e);
        if(ok)do{if(!_wcsicmp(e.szExeFile,L"NASCAR26_Steam-Win64-Shipping.exe"))ids.push_back(e.th32ProcessID);}while(Process32NextW(snap.h,&e));
        if(!ok||GetLastError()!=ERROR_NO_MORE_FILES||ids.size()!=1){message="Select exactly one running NASCAR 26 shipping process. No automatic PID choice.";return false;}
        pid=ids[0];process=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,pid);
        if(!process){message="Read-only OpenProcess failed: "+std::to_string(GetLastError());return false;}
        wchar_t p[32768]{};DWORD len=32768;USHORT pm=0,nm=0;HMODULE mod=nullptr;DWORD n=0;MODULEINFO mi{};
        if(!QueryFullProcessImageNameW(process,0,p,&len)||!IsWow64Process2(process,&pm,&nm)||pm||nm!=IMAGE_FILE_MACHINE_AMD64){message="Unsupported process architecture/path";close();return false;}
        path=p;born=creation(process);detectedHash=hash(path);if(!born||detectedHash.empty()){message="Process identity/hash unavailable";close();return false;}
        if(!EnumProcessModules(process,&mod,sizeof mod,&n)||!GetModuleInformation(process,mod,&mi,sizeof mi)){message="Module query failed";close();return false;}
        base=reinterpret_cast<std::uint64_t>(mi.lpBaseOfDll);size=mi.SizeOfImage;
        if(!resolver.open(process,pid,born,base,size,[this](const std::string& s){log(s);})){message="Mapped PE/resolver validation failed";close();return false;}
        log("build_detected sha256="+detectedHash+" size="+std::to_string(size)+" dynamic_resolution=1");
        if(!verify(message)){close();return false;}message="NASCAR26 connected / dynamic per-feature guards";log(message);return true;
    }
    Result change(std::uint64_t site,const Bytes& expected,const Bytes& desired){
        Result r;std::string check;if(!verify(check))return {false,false,check};
        // Source transaction: no debugger, privilege adjustment or remote thread.
        Handle writer(OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|PROCESS_VM_WRITE|PROCESS_VM_OPERATION|SYNCHRONIZE,FALSE,pid));
        if(!writer.h){r.message="Write access refused: OpenProcess error "+std::to_string(GetLastError())+". No patch.";log(r.message);return r;}
        if(creation(writer.h)!=born)return {false,false,"Writer process identity mismatch"};
        std::vector<HANDLE> held;std::set<DWORD> tids;
        auto resume=[&]{bool good=true;for(auto h:held){if(ResumeThread(h)==DWORD(-1)){DWORD exit=STILL_ACTIVE;if(!GetExitCodeThread(h,&exit)||exit==STILL_ACTIVE)good=false;}CloseHandle(h);}held.clear();return good;};
        bool touched=false,protectedPage=false,transientCensus=false;DWORD originalProtection=0;auto at=reinterpret_cast<void*>(base+site);
        auto require=[&](bool value,const char* name){if(!value)throw std::runtime_error(std::string(name)+" error="+std::to_string(GetLastError()));};
        try{
            // All mutation rights are acquired legitimately; existing denied thread rights fail closed.
            bool stable=false;
            for(unsigned round=0;round<4;++round){
                Handle snapshot(CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD,0));require(snapshot.h!=INVALID_HANDLE_VALUE,"Thread snapshot");
                THREADENTRY32 e{};e.dwSize=sizeof e;BOOL first=Thread32First(snapshot.h,&e);require(first!=FALSE,"Thread32First");std::vector<DWORD> ids;
                do{if(e.th32OwnerProcessID==pid)ids.push_back(e.th32ThreadID);}while(Thread32Next(snapshot.h,&e));require(GetLastError()==ERROR_NO_MORE_FILES,"Thread32Next");require(!ids.empty(),"No target threads");
                bool added=false;
                for(auto id:ids){if(tids.count(id))continue;
                    HANDLE h=OpenThread(THREAD_SUSPEND_RESUME|THREAD_GET_CONTEXT|THREAD_QUERY_LIMITED_INFORMATION,FALSE,id);
                    if(!h){
                        const DWORD error=GetLastError();
                        // ERROR_INVALID_PARAMETER is not proof that a thread exited.
                        // Corroborate absence in a NEW complete census, without another
                        // OpenThread request. Other errors (especially 5) cannot retry.
                        bool absent=false;
                        if(error==ERROR_INVALID_PARAMETER){
                            Handle fresh(CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD,0));
                            if(fresh.h!=INVALID_HANDLE_VALUE){
                                THREADENTRY32 item{};item.dwSize=sizeof item;bool seen=false;
                                if(Thread32First(fresh.h,&item)){
                                    do{if(item.th32ThreadID==id)seen=true;}while(Thread32Next(fresh.h,&item));
                                    absent=GetLastError()==ERROR_NO_MORE_FILES&&!seen;
                                }
                            }
                        }
                        transientCensus=absent;
                        throw std::runtime_error("OpenThread patch-safety refusal tid="+std::to_string(id)+" error="+std::to_string(error)+" absent_in_fresh_complete_census="+(absent?"1":"0")+"; no patch attempted");
                    }
                    if(GetProcessIdOfThread(h)!=pid){CloseHandle(h);throw std::runtime_error("Thread ownership mismatch");}
                    if(SuspendThread(h)==DWORD(-1)){DWORD err=GetLastError();CloseHandle(h);SetLastError(err);require(false,"SuspendThread");}
                    held.push_back(h);tids.insert(id);added=true;CONTEXT c{};c.ContextFlags=CONTEXT_CONTROL;
                    require(GetThreadContext(h,&c)!=FALSE,"GetThreadContext");
                    if(c.Rip>=base+site&&c.Rip<base+site+expected.size())throw std::runtime_error("Thread executing active-race patch interval; transaction declined, no patch");
                }if(!added){stable=true;break;}
            }
            require(stable,"Thread census did not stabilize");Bytes actual{};require(readAt(base+site,actual,expected.size()),"Read source");
            if(actual!=expected)throw std::runtime_error("SOURCE MISMATCH: no unexpected target overwritten");
            log("transaction_before expected="+hex(expected)+" desired="+hex(desired));
            require(VirtualProtectEx(writer.h,at,expected.size(),PAGE_EXECUTE_READWRITE,&originalProtection)!=FALSE,"VirtualProtectEx");protectedPage=true;
            SIZE_T n=0;touched=true;require(WriteProcessMemory(writer.h,at,desired.data(),expected.size(),&n)&&n==expected.size(),"WriteProcessMemory");
            require(FlushInstructionCache(writer.h,at,expected.size())!=FALSE,"FlushInstructionCache");require(readAt(base+site,actual,expected.size())&&actual==desired,"Readback mismatch");
            DWORD tmp=0;require(VirtualProtectEx(writer.h,at,expected.size(),originalProtection,&tmp)!=FALSE,"Restore page protection");protectedPage=false;
            if(!resume())throw std::runtime_error("THREAD RESUME FAILURE");
            r={true,false,"Source transaction verified"};log("transaction_pass current="+hex(desired));return r;
        }catch(const std::exception& ex){
            r.message=ex.what();bool rollback=!touched;
            if(touched&&!held.empty()){
                SIZE_T n=0;Bytes b{};DWORD tmp=0;
                bool writable=VirtualProtectEx(writer.h,at,expected.size(),PAGE_EXECUTE_READWRITE,&tmp)!=FALSE;
                rollback=writable&&WriteProcessMemory(writer.h,at,expected.data(),expected.size(),&n)&&n==expected.size()&&FlushInstructionCache(writer.h,at,expected.size())&&readAt(base+site,b,expected.size())&&b==expected;
            }
            if(protectedPage){DWORD tmp=0;if(!VirtualProtectEx(writer.h,at,expected.size(),originalProtection,&tmp))rollback=false;}
            bool resumed=resume();r.uncertain=!rollback||!resumed;
            if(transientCensus&&!touched&&!protectedPage&&resumed&&!r.uncertain)
                r.cleanup=n26::CleanupDisposition::DeferredNoPatch;
            r.message+=(r.uncertain?"; RESTORE/RESUME UNCERTAIN - stop testing":"; no change retained");log(r.message);return r;
        }
    }
    std::uint64_t moduleBase()const override{return base;}
    bool inspect(std::uint64_t address,Bytes& out,std::size_t n)override{return n<=4096&&readAt(address,out,n);}
    void recordAudit(const std::string& message)override{log("session_binding "+message);}
    std::uint64_t processLifetime()const override{return born;}
    std::uint64_t address(std::uint64_t key)override{
        // Historical RVAs are recipe identifiers only; no absolute-address fallback.
        return resolver.address(key);
    }
    bool sourceMatches(std::uint64_t key,const Bytes&)override{return resolver.validate(key);}
    bool verifyData(std::string& message)override{return verify(message);}
    bool dataScan64(std::uint64_t pattern,std::vector<std::uint64_t>& found,const std::atomic_bool& cancel,std::string& message)override{
        found.clear();const auto start=GetTickCount64();std::uint64_t total=0;
        auto fail=[&](const std::string& reason){log("data_scan64 incomplete bytes="+std::to_string(total)+" candidates_discarded="+std::to_string(found.size())+" reason="+reason);found.clear();message="Vehicle/resource scan incomplete: "+reason+"; no binding";return false;};
        if(!pattern)return fail("type resolver unavailable");
        auto limited=[&]{return cancel||GetTickCount64()-start>90000||total>16ull*1024*1024*1024;};
        for(std::uint64_t at=0x10000;at<0x7fffffff0000ull;){
            if(limited())return fail("cancelled or read budget exceeded");
            MEMORY_BASIC_INFORMATION m{};
            if(!VirtualQueryEx(process,reinterpret_cast<void*>(at),&m,sizeof m)){const DWORD error=GetLastError();if(error==ERROR_INVALID_PARAMETER)break;return fail("VirtualQueryEx error="+std::to_string(error)+" address="+std::to_string(at));}
            const auto begin=reinterpret_cast<std::uint64_t>(m.BaseAddress),end=begin+m.RegionSize;
            if(end<=at||begin>at)return fail("invalid memory interval");at=end;
            if(m.State!=MEM_COMMIT||(m.Protect&PAGE_GUARD)||((m.Protect&0xff)!=PAGE_READWRITE&&(m.Protect&0xff)!=PAGE_WRITECOPY)||(m.Type!=MEM_PRIVATE&&m.Type!=MEM_IMAGE))continue;
            for(auto pos=begin;pos<end;){
                if(limited())return fail("cancelled or read budget exceeded");
                const auto count=static_cast<std::size_t>((std::min)(end-pos,std::uint64_t(1024*1024)));Bytes b;
                auto readChunk=[&](std::uint64_t address,Bytes& bytes,std::size_t length){return !limited()&&readAt(address,bytes,length);};
                if(!completeRead(pos,count,b,cancel,readChunk))return fail("ReadProcessMemory error="+std::to_string(lastReadError)+" bytes_read="+std::to_string(lastReadBytes)+" chunk_address="+std::to_string(pos)+" chunk_size="+std::to_string(count));
                total+=count;
                for(std::size_t n=0;n+8<=b.size();n+=8){std::uint64_t v=0;std::memcpy(&v,b.data()+n,8);if(v==pattern){if(found.size()>=4096)return fail("candidate bound exceeded");found.push_back(pos+n);}}
                pos+=count;
            }
        }
        std::string identity;if(!verify(identity))return fail(identity);
        log("data_scan64 complete bytes="+std::to_string(total)+" candidates="+std::to_string(found.size()));message="Vehicle/resource data scan complete";return true;
    }
    Result compareData32(std::uint64_t at,std::uint32_t expected,std::uint32_t desired)override{
        if(!alive()||at<0x10000||at>0x7fffffff0000ull||at%4)return {false,false,"Invalid Career scalar"};
        MEMORY_BASIC_INFORMATION m{};
        if(!VirtualQueryEx(process,reinterpret_cast<void*>(at),&m,sizeof m)||m.State!=MEM_COMMIT||m.Type!=MEM_PRIVATE||m.Protect!=PAGE_READWRITE||at+4>reinterpret_cast<std::uint64_t>(m.BaseAddress)+m.RegionSize)return {false,false,"Career data page changed"};
        Handle h(OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|PROCESS_VM_WRITE|PROCESS_VM_OPERATION,FALSE,pid));
        if(!h.h||creation(h.h)!=born)return {false,false,"Career write access / process identity refused"};
        Bytes before;std::uint32_t value=0;if(!readAt(at,before,4))return {false,false,"Career scalar unreadable"};std::memcpy(&value,before.data(),4);
        if(value!=expected)return {false,false,"Career value changed concurrently; no write"};
        Bytes bytes(4);std::memcpy(bytes.data(),&desired,4);
        log("career_data32 address="+std::to_string(at)+" before="+std::to_string(expected)+" requested="+std::to_string(desired));
        bool ok=put(h.h,at,bytes);log(std::string("career_data32 readback=")+(ok?"PASS":"FAILED"));
        return {ok,!ok,ok?"Career value written; refresh the resource screen":"Career data write/readback failed; stopped"};
    }
    Result compareData(std::uint64_t at,const Bytes& expected,const Bytes& desired)override{return compareDataDetailed(at,expected,desired).result;}
    DataResult compareDataDetailed(std::uint64_t at,const Bytes& expected,const Bytes& desired)override{
        auto reject=[&](const std::string& why){log("vehicle_data refused address="+std::to_string(at)+" reason="+why);return DataResult{{false,false,why},DataOutcome::Unspecified,{}};};
        if(!alive()||!journal.good()||at<0x10000||at>0x7fffffff0000ull||at%4||expected.empty()||expected.size()!=desired.size()||desired.size()>12)return reject("Invalid bounded vehicle data operation");
        MEMORY_BASIC_INFORMATION m{};
        if(!VirtualQueryEx(process,reinterpret_cast<void*>(at),&m,sizeof m)||m.State!=MEM_COMMIT||m.Type!=MEM_PRIVATE||m.Protect!=PAGE_READWRITE||at+desired.size()>reinterpret_cast<std::uint64_t>(m.BaseAddress)+m.RegionSize)return reject("Vehicle data page changed");
        Handle h(OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|PROCESS_VM_WRITE|PROCESS_VM_OPERATION,FALSE,pid));
        if(!h.h){const DWORD error=GetLastError();return reject("Vehicle OpenProcess error="+std::to_string(error));}
        if(creation(h.h)!=born)return reject("Vehicle process identity refused");
        Bytes before;if(!readAt(at,before,expected.size()))return reject("Vehicle pre-write read unavailable");
        if(before!=expected){log("vehicle_data compare_changed address="+std::to_string(at)+" expected="+hex(expected)+" observed="+hex(before)+" write_attempted=0");return {{false,false,"Vehicle state changed before write"},DataOutcome::CompareChanged,before};}
        log("vehicle_data address="+std::to_string(at)+" before="+hex(expected)+" desired="+hex(desired));
        SIZE_T count=0;const BOOL wrote=WriteProcessMemory(h.h,reinterpret_cast<void*>(at),desired.data(),desired.size(),&count);const DWORD error=wrote?0:GetLastError();
        Bytes after;const bool readable=readAt(at,after,desired.size());
        auto result=classifyDataWrite(wrote!=FALSE,count,desired,readable,after);
        log("vehicle_data outcome="+std::to_string(static_cast<unsigned>(result.outcome))+" address="+std::to_string(at)+" write_ok="+std::to_string(wrote!=FALSE)+" write_bytes="+std::to_string(count)+" write_error="+std::to_string(error)+" read_ok="+std::to_string(readable)+" observed="+(readable?hex(after):"UNREADABLE"));
        return result;
    }
    std::uint64_t dataPage(std::uint64_t site)override{
        std::string message;if(!verify(message))return 0;Handle h(writer());if(!h.h)return 0;
        auto address=allocateNear(h.h,base+site);if(address){retained.push_back(address);log("data_only_allocation address="+std::to_string(address)+" executable=0");}return address;
    }
    bool dataWrite(std::uint64_t address,const Bytes& data)override{
        bool owned=false;for(auto a:retained)if(address>=a&&address-a<=0x2000&&data.size()<=0x2000-(address-a))owned=true;
        if(!owned||data.size()>4096)return false;Handle h(writer());return h.h&&put(h.h,address,data);
    }
    Result inlineChange(std::uint64_t site,const Bytes& expected,const Bytes& desired)override{
        if(expected.empty()||expected.size()!=desired.size()||expected.size()>64)return {false,false,"Invalid bounded inline patch"};
        log("inline_transaction rva="+std::to_string(site)+" expected="+hex(expected)+" desired="+hex(desired));return change(site,expected,desired);
    }
    #include "VisitWindows.inc"
    Result install(const Target& requested,std::uint32_t bits)override{
        if(requested.id!=4&&requested.id!=12&&requested.id!=13)return {false,false,"Failed V4 hook quarantined; data backend required"};
        if(dirty)return {false,false,"Restore owned source first"};
        if(requested.id==4&&!resolver.validate(0x43e7080))return {false,false,"Fuel capacity-field resolver failed; no patch"};
        auto guardAddress=resolver.address(requested.guardRva);
        if(!guardAddress||!resolver.validate(requested.guardRva))return {false,false,"Feature unavailable on current NASCAR26 build: resolver validation failed"};
        resolvedTarget=requested;resolvedTarget.guardRva=guardAddress-base;resolvedTarget.site=resolvedTarget.guardRva+(requested.site-requested.guardRva);
        if(!readAt(guardAddress,resolvedTarget.guard,requested.guard.size()))return {false,false,"Resolved guard unreadable"};
        const auto& t=resolvedTarget;
        // V4's failed sites are quarantined. A diagnostic redirect also exited
        // the live process before its command was armed. Never retry it from UI.
        if(diagnostic(t.id)){
            Bytes actual;bool readable=readAt(base+t.site,actual,t.original.size());
            log("failed_binding_review feature="+std::to_string(t.id)+" source_readable="+std::to_string(readable)+" expected="+hex(t.original)+" actual="+(readable?hex(actual):"unreadable")+" hook_installed=0 receiver_observed=0 gameplay_writes=0 classification=FAILED_BINDING");
            return {false,false,"FAILED binding / source diagnostic saved. No hook or gameplay write. Condition-entry redirect failed live before arming; receiver/field cause remains unresolved."};
        }
        if(dirty)return {false,false,"Restore the previous experiment first"};
        if(!journal.good())return {false,false,"Cannot preserve experiment journal; no patch"};
        std::string message;if(!verify(message))return {false,false,message};
        Bytes before;if(!guard(t)||!readAt(base+t.site,before,t.original.size())||before!=t.original)return {false,false,"TARGET MISMATCH: no write"};
        if(t.id>=14&&!diagnostic(t.id)){Bytes b;if(!helperGuard()||!readAt(base+HelperSite,b,HelperOriginal.size())||b!=HelperOriginal)return {false,false,"PLAYER HELPER TARGET MISMATCH: no write"};}
        Handle h(writer());if(!h.h)return {false,false,"Write handle refused, error="+std::to_string(GetLastError())};
        auto allocated=allocateNear(h.h,base+t.site);if(!allocated)return {false,false,"No bounded near allocation available; no source patch"};
        retained.push_back(allocated);cave=allocated;active=&t;lastCommand=-1;
        Bytes code=t.code;if(diagnostic(t.id)){code=DiagnosticPrefix;code.insert(code.end(),t.original.begin(),t.original.end());diagnosticsLogged=0;}if(!appendJump(code,cave+code.size(),base+t.site+t.original.size()))return {false,false,"Return jump out of range"};
        if(t.id>=14&&!diagnostic(t.id)){
            if(code.size()>=0x200)return {false,false,"Main payload overlaps helper"};
            code.resize(0x200,0xcc);code.insert(code.end(),HelperCode.begin(),HelperCode.end());
            if(!appendJump(code,cave+code.size(),base+HelperSite+HelperOriginal.size()))return {false,false,"Helper return jump out of range"};
        }
        Bytes data(0x1000,0);std::uint32_t ai=0x3f80a3d7,jump=0x461c4000;std::memcpy(data.data()+16,&ai,4);std::memcpy(data.data()+20,&jump,4);std::memcpy(data.data()+8,&bits,4);std::uint32_t ten=0x41200000;std::memcpy(data.data()+12,&ten,4);
        if(!put(h.h,cave,code)||!put(h.h,cave+0x1000,data))return {false,false,"Cave preparation failed; source untouched"};
        DWORD prior=0;if(!VirtualProtectEx(h.h,reinterpret_cast<void*>(cave),0x1000,PAGE_EXECUTE_READ,&prior)||!FlushInstructionCache(h.h,reinterpret_cast<void*>(cave),code.size()))return {false,false,"Code preparation/protection failed; source untouched"};
        installed.clear();if(!appendJump(installed,base+t.site,cave))return {false,false,"Source jump out of range"};installed.resize(t.original.size(),0x90);
        log("prepare feature="+std::to_string(t.id)+" rva="+std::to_string(t.site)+" cave="+std::to_string(cave)+" original="+hex(t.original)+" source_patch="+hex(installed)+" code="+hex(code)+" value_bits="+std::to_string(bits));
        // Install with a neutral command. Arm only after source restoration/installation transaction is verified.
        auto result=change(t.site,t.original,installed);mainDirty=result.ok||result.uncertain;dirty=mainDirty;
        if(!result.ok)return result;
        if(t.id>=14&&!diagnostic(t.id)){
            helperInstalled.clear();if(!appendJump(helperInstalled,base+HelperSite,cave+0x200)){auto cleaned=remove();return {false,!cleaned.ok,"Helper branch unavailable"};}helperInstalled.resize(HelperOriginal.size(),0x90);
            log("helper_prepare original="+hex(HelperOriginal)+" source_patch="+hex(helperInstalled)+" code="+hex(HelperCode));
            auto hr=change(HelperSite,HelperOriginal,helperInstalled);helperDirty=hr.ok||hr.uncertain;dirty=mainDirty||helperDirty;
            if(!hr.ok){auto cleaned=remove();hr.uncertain=hr.uncertain||!cleaned.ok;return hr;}
        }
        auto armed=arm();if(!armed.ok){auto removed=remove();if(!removed.ok)armed.uncertain=true;return armed;}
        if(diagnostic(t.id))return {true,false,"DIAGNOSTIC ONLY - no condition/physics writes; bounded receiver capture, then automatic restore."};
        return {true,false,t.pulse?"ARMED - one global execution; in-game effect UNVERIFIED. Disconnect restores.":"ON - NASCAR26 experimental target. In-game effect UNVERIFIED."};
    }
    Result arm()override{
        std::string message;if(!dirty||!active||!verify(message))return {false,dirty,"Cannot arm: "+message};
        Bytes b;if(!guard(*active)||!readAt(base+active->site,b,installed.size())||b!=installed)return {false,true,"Owned source changed; stop testing"};
        if(active->id>=14&&!diagnostic(active->id)&&!diagnostic(active->id)){Bytes hs;if(!helperDirty||!helperGuard()||!readAt(base+HelperSite,hs,helperInstalled.size())||hs!=helperInstalled)return {false,true,"Player helper source changed"};}
        Handle h(writer());if(!h.h)return {false,false,"Command write handle refused"};
        if(active->id>=14&&!diagnostic(active->id)&&!put(h.h,cave+0x1018,Bytes(16,0)))return {false,true,"Fresh identity reset failed"};
        SIZE_T wrote=0;std::uint32_t command=1;
        if(!WriteProcessMemory(h.h,reinterpret_cast<void*>(cave+0x1000),&command,4,&wrote)||wrote!=4)return {false,true,"Command write uncertain"};
        Bytes readback;if(!readAt(cave+0x1000,readback,4)||(readback!=Bytes{1,0,0,0}&&!(active->pulse&&readback==Bytes(4,0))))return {false,true,"Command readback invalid"};
        // A pulse can be consumed before readback. Zero is a valid consumed state, never permission to rearm automatically.
        log("armed feature="+std::to_string(active->id));return {true,false,"ARMED - one-shot; gameplay effect not automatically verified"};
    }
    bool pending()override{Bytes b;if(active&&diagnostic(active->id)){diagnostics();if(!readAt(cave+0x1040,b,4))return true;std::uint32_t n=0;std::memcpy(&n,b.data(),4);return n<16;}if(!dirty)return false;if(!readAt(cave+0x1000,b,4))return true;int command=b==Bytes(4,0)?0:1;if(command!=lastCommand){lastCommand=command;log("command_observed feature="+std::to_string(active?active->id:0)+" pending="+std::to_string(command)+" gameplay_effect=USER_VALIDATION_REQUIRED");}return command!=0;}
    Result remove()override{
        if(!dirty)return {true,false,"OFF"};
        diagnostics();
        if(!alive()){log("target_exit while_feature="+std::to_string(active?active->id:0)+" gameplay_effect=UNRESOLVED");dirty=false;active=nullptr;cave=0;return {true,false,"Process exited; addresses invalidated"};}
        if(!active)return {false,true,"No owned target record; stop testing"};
        // Do not issue another neutral-command write on a deferred cleanup attempt.
        Bytes command;if(!readAt(cave+0x1000,command,4))return {false,true,"Cannot read neutral command; stop testing"};
        if(command!=Bytes(4,0)){
            Handle h(writer());if(!h.h)return {false,false,"Writer access refused before neutral command; no automatic retry"};
            if(!put(h.h,cave+0x1000,Bytes(4,0)))return {false,true,"Cannot verify neutral command; stop testing"};
        }
        Result r{true,false,"restored"};r.neutralVerified=true;
        auto restoreOne=[&](std::uint64_t site,const Bytes& patch,const Bytes& original,bool& owned){
            if(!owned||!r.ok)return;
            Bytes current;if(readAt(base+site,current,original.size())&&current==original){owned=false;return;}
            auto rr=change(site,patch,original);if(rr.ok)owned=false;else{r.ok=false;r.uncertain=rr.uncertain;r.cleanup=rr.cleanup;r.message=rr.message;}
        };
        restoreOne(HelperSite,helperInstalled,HelperOriginal,helperDirty);
        restoreOne(active->site,installed,active->original,mainDirty);
        dirty=mainDirty||helperDirty;
        if(r.ok&&!dirty){log("restore_pass feature="+std::to_string(active->id)+" retained_neutral_cave="+std::to_string(cave));active=nullptr;cave=0;r.message="OFF - all owned sources restored. Neutral allocation retained until game exit; prior gameplay values are not rolled back.";}
        return r;
    }
};
std::unique_ptr<Memory> windowsMemory(){return std::make_unique<WindowsMemory>();}
}
