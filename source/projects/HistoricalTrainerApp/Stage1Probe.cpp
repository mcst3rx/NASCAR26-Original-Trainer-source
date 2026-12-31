// Read-only Phase 4 observer. No Trainer initialization, dispatcher or update
// loop is called. OpenProcess requests read/query/synchronize rights only.
#include "AppController.h"
#include "RuntimeAudit.h"
#include "tests/MockProcessMemory.h"
#include "RuntimeCompatibility/Stage1Psapi.h"
#include <windows.h>
#include <tlhelp32.h>
#include <iostream>
#include <sstream>
using namespace app;using namespace historical;
static std::string address(Address at){std::ostringstream s;s<<"0x"<<std::hex<<at;return s.str();}
int wmain(int argc,wchar_t** argv){
    if(argc!=3)return 2;std::wstring mode=argv[1];bool mock=mode==L"--mock"||mode==L"--mock-ambiguous"||mode==L"--mock-missing"||mode==L"--mock-mismatch";
    if(!mock&&mode!=L"--live-read-only")return 2;
    std::ofstream out{std::filesystem::path(argv[2])};if(!out)return 2;
    auto emit=[&](const std::string& value){out<<"{\"timestamp_utc\":"<<auditQuote(auditTimestamp())<<','<<value<<"}\n";out.flush();if(!out)throw std::runtime_error("stage1 log failure");};
    std::unique_ptr<ProcessMemory> memory;
    if(mock){auto m=std::make_unique<MockProcessMemory>();
        if(mode==L"--mock-ambiguous")m->duplicatePattern(0);
        if(mode==L"--mock-missing")m->seed(m->sources[0],{0xcc});
        if(mode==L"--mock-mismatch")m->seed(m->sources[0]+2,{0x98});
        memory=std::move(m);
    }else memory=makeWindowsProcessMemory();
    Scheduler scheduler([]{return GetTickCount64();});AppController ports(*memory,scheduler);
    try{
        emit("\"event\":\"session\",\"mock\":"+std::string(mock?"true":"false"));
        std::vector<int> candidates;for(auto& p:memory->processes())if(p.name=="NASCAR25_Steam-Win64-Shipping")candidates.push_back(p.id);
        emit("\"event\":\"discovery\",\"candidate_count\":"+std::to_string(candidates.size()));
        if(candidates.size()!=1)throw std::runtime_error("Target must have exactly one process; no process opened.");
        int pid=candidates[0];Address h=memory->open(PROCESS_QUERY_INFORMATION|PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,false,pid);
        emit("\"event\":\"open\",\"pid\":"+std::to_string(pid)+",\"success\":"+(h?"true":"false")+",\"access\":\"0x101410\",\"error\":"+std::to_string(h?0:memory->lastError()));
        if(!h)throw std::runtime_error("Read-only open failed; no privilege/elevation/bypass attempted.");
        bool wow=false;if(!memory->wow64(h,wow)||wow)throw std::runtime_error("Target architecture could not be validated as x64.");
        Module module{};
        if(mock)module=memory->module(pid);
        if(!mock){
        auto observed=discoverReadOnlyModule(h);module=observed.bounds;
        int length=WideCharToMultiByte(CP_UTF8,0,observed.path.c_str(),-1,nullptr,0,nullptr,nullptr);std::string path(static_cast<std::size_t>(length),0);
        if(length>0){WideCharToMultiByte(CP_UTF8,0,observed.path.c_str(),-1,path.data(),length,nullptr,nullptr);path.pop_back();}
        emit("\"event\":\"target_file\",\"path\":"+auditQuote(path));
        emit("\"event\":\"module_validation\",\"method\":\"PSAPI_same_read_query_handle\",\"module_count\":"+std::to_string(observed.moduleCount)+",\"live_x64_pe_header_matches\":true,\"image_path_matches\":true");
        }
        emit("\"event\":\"module\",\"base\":"+auditQuote(address(module.base))+",\"size\":"+std::to_string(module.size)+",\"filename\":\"NASCAR25_Steam-Win64-Shipping.exe\"");
        ports.engine().processHandle=h;bool all=true;
        for(int slot:RestoreOrder){
            const char* pattern=slot==12?PrerequisiteAob12:slot==13?PrerequisiteAob13:hookFor(slot).aob;
            const char* name=slot==12?"shared-prerequisite-12":slot==13?"shared-prerequisite-13":hookFor(slot).id;
            const Bytes& expected=slot==12?PrerequisiteRestore12:slot==13?PrerequisiteRestore13:hookFor(slot).restore;
            unsigned offset=slot==12?1:slot==13?3:0;
            auto matches=scanExecutable(ports,[h]{return h;},module.base,module.base+module.size,pattern);
            std::string rows="[";bool originals=true;
            for(auto match:matches){Bytes before(expected.size());std::size_t count=0;bool ok=memory->read(h,match+offset,before.data(),before.size(),count)&&count==before.size();before.resize(count);bool equal=ok&&before==expected;originals&=equal;
                if(rows.size()>1)rows+=',';rows+="{\"match_address\":"+auditQuote(address(match))+",\"site_address\":"+auditQuote(address(match+offset))+",\"live_rva\":"+auditQuote(address(match+offset-module.base))+",\"original_bytes_match\":"+(equal?"true":"false")+",\"bytes_hex\":"+auditQuote(auditHex(before))+"}";
            }rows+=']';
            std::string result=matches.empty()?"MISSING":matches.size()>1?"AMBIGUOUS":!originals?"MISMATCHED":"PASS";all&=result=="PASS";
            emit("\"event\":\"signature\",\"slot\":"+std::to_string(slot)+",\"name\":"+auditQuote(name)+",\"pattern\":"+auditQuote(pattern)+",\"match_count\":"+std::to_string(matches.size())+",\"site_displacement\":"+std::to_string(offset)+",\"expected_original_hex\":"+auditQuote(auditHex(expected))+",\"matches\":"+rows+",\"original_game_rva\":null,\"relocation_delta\":null,\"classification\":"+auditQuote(result));
            std::cout<<name<<": "<<result<<" ("<<matches.size()<<")\n";
        }
        bool alive=memory->alive(h);memory->close();emit("\"event\":\"complete\",\"all_signatures_pass\":"+std::string(all?"true":"false")+",\"process_alive_at_end\":"+(alive?"true":"false")+",\"windows_backend_instances\":"+std::to_string(windowsBackendInstances())+",\"writes\":0,\"allocations\":0,\"protection_changes\":0,\"privilege_changes\":0");return all&&alive?0:3;
    }catch(const std::exception& e){memory->close();emit("\"event\":\"stopped\",\"reason\":"+auditQuote(e.what())+",\"writes\":0");std::cerr<<e.what()<<'\n';return 4;}
}
