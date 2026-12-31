#include "Nascar26.h"
#include "WindowsResolver.h"
#include "ActiveRaceGuard.h"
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
namespace n26 {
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
    std::ofstream journal;
    void log(const std::string& s){SYSTEMTIME t{};GetSystemTime(&t);journal<<t.wYear<<'-'<<t.wMonth<<'-'<<t.wDay<<'T'<<t.wHour<<':'<<t.wMinute<<':'<<t.wSecond<<'.'<<t.wMilliseconds<<"Z pid="<<pid<<" base=0x"<<std::hex<<base<<std::dec<<" "<<s<<'\n';journal.flush();}
    static std::string hex(const Bytes& b){std::string s;const char*x="0123456789abcdef";for(auto v:b){s+=x[v>>4];s+=x[v&15];}return s;}
public:
    WindowsMemory(){wchar_t exe[32768]{};GetModuleFileNameW(nullptr,exe,32768);auto p=std::filesystem::path(exe).parent_path()/("nascar26-dev-"+std::to_string(GetCurrentProcessId())+".log");journal.open(p,std::ios::app);}
    ~WindowsMemory()override{close();}
    bool alive()const override{return process&&WaitForSingleObject(process,0)==WAIT_TIMEOUT;}
    void close()override{resolver.clear();if(process)CloseHandle(process);process=nullptr;pid=0;base=born=0;}
    bool verify(std::string& message)override{
        if(!alive()||GetProcessId(process)!=pid||creation(process)!=born){message="PROCESS IDENTITY LOST";return false;}
        
        HMODULE mod=nullptr;DWORD n=0;MODULEINFO mi{};wchar_t p[32768]{};
        if(!EnumProcessModules(process,&mod,sizeof mod,&n)||!GetModuleInformation(process,mod,&mi,sizeof mi)||!GetModuleFileNameExW(process,mod,p,32768)||_wcsicmp(p,path.c_str())||reinterpret_cast<std::uint64_t>(mi.lpBaseOfDll)!=base||mi.SizeOfImage!=size){message="MODULE IDENTITY MISMATCH";return false;}
        if(!resolver.address(0x443fb50)){message="Feature18 unavailable: resolver validation failed";return false;}
        // Full independently captured function guard. Normalize only our exact patch interval.
        auto observed=ActiveRaceFunction;SIZE_T captured=0;
        if(!ReadProcessMemory(process,reinterpret_cast<void*>(resolver.address(0x443fb50)),observed.data(),observed.size(),&captured)||captured!=observed.size()){
            message="ACTIVE RACE FUNCTION READ FAILED";return false;
        }
        std::copy(Original.begin(),Original.end(),observed.begin()+0x70);
        if(!resolve26::matches(resolve26::Bytes(observed.begin(),observed.end()),*resolver.recipe(0x443fb50))){message="ACTIVE RACE CONTEXT MISMATCH";return false;}
        return true;
    }
    bool connect(std::string& message)override{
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
        message="Connected: NASCAR26 / dynamic per-feature resolution. Local DEV V7.1";
        log("connect_verified sha256="+detectedHash+" created="+std::to_string(born));return true;
    }
    bool read(Bytes& b)override{SIZE_T n=0;return alive()&&resolver.address(0x443fb50)&&ReadProcessMemory(process,reinterpret_cast<void*>((resolver.address(0x443fb50)+0x70)),b.data(),b.size(),&n)&&n==b.size();}
    Result change(const Bytes& expected,const Bytes& desired)override{
        Result r;std::string check;if(!verify(check))return {false,false,check};
        // No debugger, privilege adjustment, remote thread, allocation or fallback path.
        Handle writer(OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|PROCESS_VM_WRITE|PROCESS_VM_OPERATION|SYNCHRONIZE,FALSE,pid));
        if(!writer.h){r.message="Write access refused: OpenProcess error "+std::to_string(GetLastError())+". No patch.";log(r.message);return r;}
        if(creation(writer.h)!=born)return {false,false,"Writer process identity mismatch"};
        std::vector<HANDLE> held;std::set<DWORD> tids;
        auto resume=[&]{bool good=true;for(auto h:held){if(ResumeThread(h)==DWORD(-1)){DWORD exit=STILL_ACTIVE;if(!GetExitCodeThread(h,&exit)||exit==STILL_ACTIVE)good=false;}CloseHandle(h);}held.clear();return good;};
        bool touched=false,protectedPage=false;DWORD originalProtection=0;auto at=reinterpret_cast<void*>((resolver.address(0x443fb50)+0x70));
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
                    require(h!=nullptr,"Thread patch-safety access denied (no patch)");
                    if(GetProcessIdOfThread(h)!=pid){CloseHandle(h);throw std::runtime_error("Thread ownership mismatch");}
                    if(SuspendThread(h)==DWORD(-1)){DWORD err=GetLastError();CloseHandle(h);SetLastError(err);require(false,"SuspendThread");}
                    held.push_back(h);tids.insert(id);added=true;CONTEXT c{};c.ContextFlags=CONTEXT_CONTROL;
                    require(GetThreadContext(h,&c)!=FALSE,"GetThreadContext");
                    if(c.Rip>=(resolver.address(0x443fb50)+0x70)&&c.Rip<(resolver.address(0x443fb50)+0x70)+Original.size())throw std::runtime_error("Thread executing active-race patch interval; transaction declined, no patch");
                }if(!added){stable=true;break;}
            }
            require(stable,"Thread census did not stabilize");Bytes actual{};require(read(actual),"Read source");
            if(actual!=expected)throw std::runtime_error("SOURCE MISMATCH: no unexpected target overwritten");
            log("transaction_before expected="+hex(expected)+" desired="+hex(desired));
            require(VirtualProtectEx(writer.h,at,Original.size(),PAGE_EXECUTE_READWRITE,&originalProtection)!=FALSE,"VirtualProtectEx");protectedPage=true;
            SIZE_T n=0;touched=true;require(WriteProcessMemory(writer.h,at,desired.data(),Original.size(),&n)&&n==Original.size(),"WriteProcessMemory");
            require(FlushInstructionCache(writer.h,at,Original.size())!=FALSE,"FlushInstructionCache");require(read(actual)&&actual==desired,"Readback mismatch");
            DWORD tmp=0;require(VirtualProtectEx(writer.h,at,Original.size(),originalProtection,&tmp)!=FALSE,"Restore page protection");protectedPage=false;
            if(!resume())throw std::runtime_error("THREAD RESUME FAILURE");
            r={true,false,"Source transaction verified"};log("transaction_pass current="+hex(desired));return r;
        }catch(const std::exception& ex){
            r.message=ex.what();bool rollback=!touched;
            if(touched&&!held.empty()){
                SIZE_T n=0;Bytes b{};DWORD tmp=0;
                bool writable=VirtualProtectEx(writer.h,at,Original.size(),PAGE_EXECUTE_READWRITE,&tmp)!=FALSE;
                rollback=writable&&WriteProcessMemory(writer.h,at,expected.data(),Original.size(),&n)&&n==Original.size()&&FlushInstructionCache(writer.h,at,Original.size())&&read(b)&&b==expected;
            }
            if(protectedPage){DWORD tmp=0;if(!VirtualProtectEx(writer.h,at,Original.size(),originalProtection,&tmp))rollback=false;}
            bool resumed=resume();r.uncertain=!rollback||!resumed;
            r.message+=(r.uncertain?"; RESTORE/RESUME UNCERTAIN - stop testing":"; no change retained");log(r.message);return r;
        }
    }
};
std::unique_ptr<Memory> windowsMemory(){return std::make_unique<WindowsMemory>();}
}
