// Controlled install/readback/restore observer; historical core is linked unchanged.
#include "AppController.h"
#include "RuntimeAudit.h"
#include "tests/MockProcessMemory.h"
#include "RuntimeCompatibility/Stage1Psapi.h"
#include "RuntimeCompatibility/Stage23Memory.h"
#include "RuntimeCompatibility/PatchThreadGuard.h"
#include "Stage23Target.generated.h"
#include <iostream>
#include <cstring>
#include <algorithm>
using namespace app;using namespace historical;
static void require(bool ok,const std::string& text){if(!ok)throw std::runtime_error(text);}
static Bytes readExact(ProcessMemory& m,Address h,Address a,std::size_t n){Bytes b(n);std::size_t got=0;require(m.read(h,a,b.data(),n,got)&&got==n,"Read failed at "+std::to_string(a));return b;}
static Address targetOf(Address at,const Bytes& b,std::size_t offset){require(b.at(offset)==0xe9,"Missing E9");std::int32_t displacement=0;std::memcpy(&displacement,b.data()+offset+1,4);return at+offset+5+static_cast<Address>(static_cast<std::int64_t>(displacement));}
static Bytes restoreFor(int s){return s==12?PrerequisiteRestore12:s==13?PrerequisiteRestore13:hookFor(s).restore;}
static const char* nameFor(int s){return s==12?"shared-prerequisite-12":s==13?"shared-prerequisite-13":hookFor(s).id;}
#ifdef NEUTRAL_EXECUTION
#include "RuntimeCompatibility/NeutralRun.h"
#endif
int wmain(int argc,wchar_t** argv){
    if(argc!=3)return 2;std::wstring mode=argv[1];bool mock=mode.rfind(L"--mock",0)==0;
#ifdef PROBE_OFFLINE_ONLY
    if(!mock){std::cerr<<"This diagnostic build supports mock mode only; live testing remains stopped.\n";return 2;}
#endif
#ifdef NEUTRAL_EXECUTION
    if(!mock&&mode!=L"--live-neutral")return 2;
#else
    if(!mock&&mode!=L"--live-install-restore")return 2;
#endif
    std::filesystem::path path(argv[2]);if(std::filesystem::exists(path))return 2;
    std::ofstream log(path);if(!log)return 2;
    auto emit=[&](const std::string& s){log<<"{\"timestamp_utc\":"<<auditQuote(auditTimestamp())<<','<<s<<"}\n";log.flush();require(bool(log),"Audit log failure");};
    emit("\"event\":\"session\",\"mock\":"+std::string(mock?"true":"false")+",\"scope\":\"Stage 2/3 install/restore only\",\"signature_rescan\":false,\"stage1_log_sha256\":"+auditQuote(SavedStage1Hash));
    std::vector<std::vector<int>> groups{{13,12,9}};for(const auto& hook:Hooks)if(hook.slot!=9)groups.push_back({hook.slot});
#ifdef NEUTRAL_EXECUTION
    for(std::size_t i=1;i<groups.size();++i)groups[i].insert(groups[i].begin(),{13,12,9});
    emit("\"event\":\"neutral_scope\",\"game_threads_run_between_install_and_restore\":true,\"one_feature_per_group\":true");
#endif
    unsigned passed=0;
    try{for(std::size_t g=0;g<groups.size();++g){
        auto slots=groups[g];std::unique_ptr<ProcessMemory> raw;MockProcessMemory* fixture=nullptr;
        if(mock){auto p=std::make_unique<MockProcessMemory>();fixture=p.get();raw=std::move(p);}else raw=makeWindowsProcessMemory();
        auto memoryLog=path;memoryLog+=L".group"+std::to_wstring(g)+L".writes.jsonl";
        Stage23Memory memory(std::make_unique<RuntimeAudit>(std::move(raw),memoryLog),emit);
        Scheduler scheduler([]{return GetTickCount64();});AppController ports(memory,scheduler);auto& core=ports.engine();
        Address h=0;PatchThreadGuard guard;bool held=false,installedAny=false;std::map<int,Address> sources;
        std::map<int,std::uint32_t> initialProtection;std::vector<Address> caves;
#ifdef NEUTRAL_EXECUTION
        auto cancelPath=path;cancelPath+=L".cancel";
        NeutralRun neutral(memory,ports,guard,held,mock,mock?fixture->pid:SavedPid,emit,cancelPath);
#endif
        try{
            int pid=mock?fixture->pid:SavedPid;
            auto processes=memory.processes();unsigned matches=0;
            for(auto p:processes)if(p.name=="NASCAR25_Steam-Win64-Shipping"){++matches;require(p.id==pid,"Target PID changed; fresh Stage 1 required");}
            require(matches==1,"Target process inventory changed");require(memory.responding(pid),"Game not responding before test");
            h=memory.open(0x101438,false,pid);require(h!=0,"OpenProcess query/read/write/operation denied: "+std::to_string(memory.lastError()));
            core.processHandle=h;core.processIs64=true;core.pid=pid;
            if(!mock){
                FILETIME created{},exit{},kernel{},user{};require(GetProcessTimes(reinterpret_cast<HANDLE>(h),&created,&exit,&kernel,&user)!=0,"GetProcessTimes failed");
                require(((Address(created.dwHighDateTime)<<32)|created.dwLowDateTime)==SavedCreation,"Process lifetime changed; fresh Stage 1 required");
                auto module=discoverReadOnlyModule(h);require(module.bounds.base==SavedBase&&module.bounds.size==SavedSize,"Module changed; fresh Stage 1 required");
                require(module.path==SavedPath,"Target path changed");
            }
            emit("\"event\":\"target_gate\",\"group\":"+std::to_string(g)+",\"pid\":"+std::to_string(pid)+",\"result\":\"PASS\"");
            std::vector<std::pair<Address,Address>> spans;
            for(auto s:slots){auto a=mock?fixture->sources.at(s):SavedSources.at(s);sources[s]=a;core.S[s]=a;auto original=restoreFor(s);spans.push_back({a,a+original.size()});
                Region region{};require(memory.query(h,a,region),"Source protection query failed");initialProtection[s]=region.protect;
                if(mock&&g==0&&s==13&&mode==L"--mock-original-mismatch")fixture->seed(a,{0x90});
                auto before=readExact(memory,h,a,original.size());emit("\"event\":\"original_gate\",\"slot\":"+std::to_string(s)+",\"address\":"+std::to_string(a)+",\"before_hex\":"+auditQuote(auditHex(before))+",\"expected_hex\":"+auditQuote(auditHex(original)));
                require(before==original,"Original bytes mismatch; STOP");
            }
            if(mock&&g==0){
                if(mode==L"--mock-protection-failure")fixture->failingProtect.insert(sources[13]);
                if(mode==L"--mock-partial-write")fixture->failingWrites[sources[13]]=1;
                if(mode==L"--mock-allocation-failure")fixture->failAllocation=true;
                if(mode==L"--mock-rel32")fixture->forcedAllocation=0x900000000ULL;
            }
            // The current request requires immediate mechanical restoration.
            // Keep target threads paused for this whole short transaction; no
            // execution or game-semantic result is claimed from this test.
            if(!mock){guard.pause(static_cast<DWORD>(pid),spans);held=true;}
            emit("\"event\":\"transaction_pause\",\"threads\":"+std::to_string(guard.count())+",\"execution_observation\":\"NOT_TESTED\"");
            for(auto s:slots){
                auto a=sources.at(s);auto original=restoreFor(s);require(readExact(memory,h,a,original.size())==original,"Immediate pre-write original mismatch");
                Bytes patch,caveBytes;Address cave=0;
                if(s==12||s==13){
                    patch=s==12?PrerequisitePatch12:PrerequisitePatch13;core.T[s]=1;installedAny=true;
                    require(core.writeMemory(a,patch),"Prerequisite write failed");
                }else{
                    const auto& hook=hookFor(s);Bytes code=hook.instructions;
                    // In a neutral single-hook test, velocity's captured-pointer
                    // dependency is an allocated zero data cell, not a second hook.
                    if(s==10){
#ifdef NEUTRAL_EXECUTION
                        Address aux=core.T[9];require(aux>=0x10000,"Capture prerequisite not installed");
#else
                        Address aux=ports.allocate(h,0,0x1000,0x3000,0x40);require(aux,"Auxiliary allocation failed");caves.push_back(aux);
#endif
                        for(unsigned i=1;i<8;++i)code[3+i]=std::uint8_t(aux>>(8*i));
                        emit("\"event\":\"neutral_pointer_dependency\",\"address\":"+std::to_string(aux+0x1c)+",\"capture_hook_installed\":"+(core.T[9]?std::string("true"):std::string("false")));}
                    installedAny=true;cave=createCodeCave(ports,h,true,a,code,hook.extraNops);core.T[s]=cave;caves.push_back(cave);
                    require(cave>=0x10000,"Invalid cave address");
                    caveBytes=readExact(memory,h,cave,code.size()+5);require(std::equal(code.begin(),code.end(),caveBytes.begin()),"Cave template mismatch");
                    patch=readExact(memory,h,a,original.size());require(patch.size()==hook.extraNops+5&&targetOf(a,patch,0)==cave,"Source jump target mismatch");
                    require(std::all_of(patch.begin()+5,patch.end(),[](auto b){return b==0x90;}),"Source NOP mismatch");
                    require(targetOf(cave,caveBytes,code.size())==a+original.size(),"Return target mismatch");
                    require(rel32Fits(a+5,cave)&&rel32Fits(cave+caveBytes.size(),a+original.size()),"rel32 out of range");
                    for(auto option:Options)if(option.slot==s){auto flag=readExact(memory,h,cave+option.flagOffset,4);require(flag==Bytes(4,0),"Non-neutral option flag");
                        emit("\"event\":\"neutral_flag\",\"option\":"+std::to_string(option.number)+",\"slot\":"+std::to_string(s)+",\"address\":"+std::to_string(cave+option.flagOffset)+",\"bytes_hex\":\"00000000\"");}
                }
                auto readback=readExact(memory,h,a,patch.size());require(readback==patch,"Patch readback mismatch");require(!memory.failed,"OS transition failed");
                Region region{};require(memory.query(h,a,region)&&region.protect==initialProtection[s],"Source protection did not return to original");
                emit("\"event\":\"install_verified\",\"slot\":"+std::to_string(s)+",\"name\":"+auditQuote(nameFor(s))+",\"source\":"+std::to_string(a)+",\"before_hex\":"+auditQuote(auditHex(original))+",\"patch_hex\":"+auditQuote(auditHex(patch))+",\"readback_hex\":"+auditQuote(auditHex(readback))+",\"cave\":"+std::to_string(cave)+",\"cave_hex\":"+auditQuote(auditHex(caveBytes))+",\"cave_template\":"+auditQuote(cave?"PASS":"NOT_APPLICABLE")+",\"result\":\"PASS\"");
            }
            if(mock&&g==0&&mode==L"--mock-restore-failure")fixture->failingWrites[sources[9]]=100;
#ifdef NEUTRAL_EXECUTION
            neutral.observe(slots,fixture,mode);
            bool stopped=neutral.cleanup(slots);
#else
            bool stopped=ports.stop();
#endif
            require(stopped&&!memory.failed,"Restore/protection/release failure; STOP");
            h=memory.open(0x101410,false,pid);require(h&&memory.alive(h),"Post-restore read handle/process unavailable");
            for(auto s:slots){auto a=sources[s];auto original=restoreFor(s);auto after=readExact(memory,h,a,original.size());Region region{};
                bool equal=after==original;require(memory.query(h,a,region)&&region.protect==initialProtection[s],"Final protection mismatch");
                emit("\"event\":\"restore_verified\",\"slot\":"+std::to_string(s)+",\"source\":"+std::to_string(a)+",\"restore_hex\":"+auditQuote(auditHex(original))+",\"readback_hex\":"+auditQuote(auditHex(after))+",\"match\":"+(equal?"true":"false"));require(equal,"Final source bytes mismatch");}
            for(auto a:caves){Region region{};require(memory.query(h,a,region)&&region.state==MEM_FREE,"Allocation not released");}
            require(memory.allocations.empty(),"Allocation journal not empty");
            if(held){held=false;require(guard.resume(),"Thread resume failed; STOP");}
            require(memory.alive(h)&&memory.responding(pid),"Game exited/hung after restoration");memory.close();
#ifdef NEUTRAL_EXECUTION
            emit("\"event\":\"group_complete\",\"group\":"+std::to_string(g)+",\"result\":\"PASS\",\"game_alive_responsive\":true,\"allocations_released\":true,\"neutral_execution\":\"STABLE_RUNNING_WINDOW_HITS_NOT_INFERRED\"");
#else
            emit("\"event\":\"group_complete\",\"group\":"+std::to_string(g)+",\"result\":\"PASS\",\"game_alive_responsive\":true,\"allocations_released\":true,\"neutral_execution\":\"NOT_TESTED_THREADS_PAUSED\"");
#endif
            ++passed;
        }catch(const std::exception& e){
            emit("\"event\":\"hard_stop\",\"group\":"+std::to_string(g)+",\"reason\":"+auditQuote(e.what()));
            if(mock){emit("\"event\":\"failure_process_state\",\"mock\":true,\"alive\":"+std::string(memory.alive(h)?"true":"false")+",\"exit_code\":null");}
            else if(h){
                // Observe the existing handle only; do not reopen or alter target.
                DWORD exitCode=0;BOOL exitOk=GetExitCodeProcess(reinterpret_cast<HANDLE>(h),&exitCode);DWORD exitError=exitOk?0:GetLastError();
                DWORD waitResult=WaitForSingleObject(reinterpret_cast<HANDLE>(h),0);DWORD waitError=waitResult==WAIT_FAILED?GetLastError():0;
                emit("\"event\":\"failure_process_state\",\"mock\":false,\"exit_query_success\":"+std::string(exitOk?"true":"false")+",\"exit_code\":"+(exitOk?std::to_string(exitCode):"null")+",\"exit_query_error\":"+std::to_string(exitError)+",\"wait_result\":"+std::to_string(waitResult)+",\"wait_error\":"+std::to_string(waitError));
            }
            // Cleanup only; never advance to another group after an error.
            bool clean=!installedAny;
            if(installedAny){try{
#ifdef NEUTRAL_EXECUTION
                clean=neutral.cleanup(slots);
#else
                clean=ports.stop();
#endif
            }catch(const std::exception& cleanupError){clean=false;emit("\"event\":\"cleanup_exception\",\"reason\":"+auditQuote(cleanupError.what()));}
             catch(...){clean=false;emit("\"event\":\"cleanup_exception\",\"reason\":\"Non-standard exception\"");}}
            if(held){held=false;if(!guard.resume())clean=false;}
            emit("\"event\":\"stop_cleanup\",\"clean\":"+(clean?std::string("true"):std::string("false"))+",\"retained_allocations\":"+std::to_string(ports.retainedAllocations()));
            throw;
        }
    }
    emit("\"event\":\"complete\",\"result\":\"PASS_INSTALL_RESTORE_ONLY\",\"groups_passed\":"+std::to_string(passed)+",\"windows_backends\":"+std::to_string(windowsBackendInstances())+",\"option_actions\":0");return 0;
    }catch(const std::exception& e){emit("\"event\":\"complete\",\"result\":\"STOPPED\",\"groups_passed\":"+std::to_string(passed)+",\"reason\":"+auditQuote(e.what())+",\"windows_backends\":"+std::to_string(windowsBackendInstances()));std::cerr<<e.what()<<'\n';return 3;}
}
