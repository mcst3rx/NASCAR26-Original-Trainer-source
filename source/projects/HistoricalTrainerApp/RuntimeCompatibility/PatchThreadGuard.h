#pragma once
#include <windows.h>
#include <tlhelp32.h>
#include <vector>
#include <utility>
#include <stdexcept>
#include <set>
#include <cstdint>
namespace app {
// Test-transaction adapter only. Never changes a thread's context. It pauses
// existing target threads and declines a patch when RIP overlaps changed code.
class PatchThreadGuard {
    std::vector<HANDLE> threads;
    std::vector<std::pair<DWORD,std::uint64_t>> sampled;
public:
    PatchThreadGuard()=default;
    PatchThreadGuard(const PatchThreadGuard&)=delete;
    ~PatchThreadGuard(){for(auto h:threads){ResumeThread(h);CloseHandle(h);}}
    void pause(DWORD pid,const std::vector<std::pair<std::uint64_t,std::uint64_t>>& spans){
        try{
            std::set<DWORD> held;
            for(unsigned round=0;round<4;++round){
                HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD,0);
                if(snap==INVALID_HANDLE_VALUE)throw std::runtime_error("Thread snapshot failed: "+std::to_string(GetLastError()));
                THREADENTRY32 e{};e.dwSize=sizeof e;BOOL ok=Thread32First(snap,&e);std::vector<DWORD> ids;
                if(ok)do{if(e.th32OwnerProcessID==pid)ids.push_back(e.th32ThreadID);}while(Thread32Next(snap,&e));
                DWORD error=GetLastError();CloseHandle(snap);
                if(!ok||error!=ERROR_NO_MORE_FILES||ids.empty())throw std::runtime_error("Thread enumeration incomplete");
                bool added=false;
                for(auto id:ids){
                    if(held.count(id))continue;
                    HANDLE h=OpenThread(THREAD_SUSPEND_RESUME|THREAD_GET_CONTEXT|THREAD_QUERY_LIMITED_INFORMATION,FALSE,id);
                    if(!h)throw std::runtime_error("OpenThread failed: "+std::to_string(GetLastError()));
                    if(SuspendThread(h)==DWORD(-1)){DWORD err=GetLastError();CloseHandle(h);throw std::runtime_error("SuspendThread failed: "+std::to_string(err));}
                    threads.push_back(h);held.insert(id);added=true;
                    CONTEXT ctx{};ctx.ContextFlags=CONTEXT_CONTROL;
                    if(!GetThreadContext(h,&ctx))throw std::runtime_error("GetThreadContext failed");
                    sampled.push_back({id,ctx.Rip});
                    for(auto span:spans)if(ctx.Rip>=span.first&&ctx.Rip<span.second)throw std::runtime_error("Thread RIP overlaps source/cave; transaction declined before mutation");
                }
                if(!added)return;
            }
            throw std::runtime_error("Thread census did not stabilize; transaction declined");
        }catch(...){resume();throw;}
    }
    std::size_t count()const{return threads.size();}
    const auto& instructionPointers()const{return sampled;}
    bool resume(){
        bool ok=true;for(auto h:threads){if(ResumeThread(h)==DWORD(-1)){DWORD code=0;if(!GetExitCodeThread(h,&code)||code==STILL_ACTIVE)ok=false;}CloseHandle(h);}threads.clear();sampled.clear();return ok;
    }
};
}
