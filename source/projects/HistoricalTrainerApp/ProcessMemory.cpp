#include "ProcessMemory.h"
#include "ModuleScanner.h"
#include <windows.h>
#include <tlhelp32.h>
#include <mutex>
#include <atomic>
namespace app {
using namespace historical;
static std::string utf8(const wchar_t* value){
    int count=WideCharToMultiByte(CP_UTF8,0,value,-1,nullptr,0,nullptr,nullptr);
    if(count<=1)return {};std::string result(static_cast<std::size_t>(count),0);
    WideCharToMultiByte(CP_UTF8,0,value,-1,result.data(),count,nullptr,nullptr);result.pop_back();return result;
}
class WindowsProcessMemory final:public ProcessMemory {
    std::vector<HANDLE> handles;
    std::atomic<unsigned> error{0};
    std::optional<DWORD> initialDebugAttributes;
    static HANDLE handle(Address x){return reinterpret_cast<HANDLE>(x);}
    bool outcome(BOOL ok){error=ok?0:GetLastError();return ok!=FALSE;}
public:
    ~WindowsProcessMemory()override{close();}
    bool mock()const override{return false;}
    SystemInfo systemInfo()override{SYSTEM_INFO s{};GetSystemInfo(&s);return {reinterpret_cast<Address>(s.lpMinimumApplicationAddress),reinterpret_cast<Address>(s.lpMaximumApplicationAddress),s.dwAllocationGranularity};}
    std::vector<Process> processes()override{
        std::vector<Process> result;HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
        if(snapshot==INVALID_HANDLE_VALUE){error=GetLastError();return result;}
        PROCESSENTRY32W e{};e.dwSize=sizeof e;
        if(Process32FirstW(snapshot,&e))do{
            std::string name=utf8(e.szExeFile);
            if(name.size()>=4 && _stricmp(name.c_str()+name.size()-4,".exe")==0)name.resize(name.size()-4);
            result.push_back({static_cast<int>(e.th32ProcessID),name});
        }while(Process32NextW(snapshot,&e));
        CloseHandle(snapshot);return result;
    }
    bool responding(int pid)override{
        struct Query{DWORD pid;bool responsive;};Query q{static_cast<DWORD>(pid),true};
        EnumWindows([](HWND window,LPARAM value)->BOOL{
            auto& query=*reinterpret_cast<Query*>(value);DWORD owner=0;GetWindowThreadProcessId(window,&owner);
            if(owner==query.pid && IsWindowVisible(window) && IsHungAppWindow(window))query.responsive=false;
            return TRUE;
        },reinterpret_cast<LPARAM>(&q));return q.responsive;
    }
    Address open(std::uint32_t access,bool inherit,int pid)override{
        HANDLE h=OpenProcess(access,inherit?TRUE:FALSE,static_cast<DWORD>(pid));
        if(h)handles.push_back(h);else error=GetLastError();return reinterpret_cast<Address>(h);
    }
    bool alive(Address h)override{return h && WaitForSingleObject(handle(h),0)==WAIT_TIMEOUT;}
    bool wow64(Address h,bool& wow)override{BOOL value=FALSE;BOOL ok=IsWow64Process(handle(h),&value);wow=value!=FALSE;return outcome(ok);}
    bool debugPrivilege(unsigned attributes)override{
        HANDLE token=nullptr;if(!OpenProcessToken(GetCurrentProcess(),TOKEN_ADJUST_PRIVILEGES|TOKEN_QUERY,&token))return outcome(FALSE);
        TOKEN_PRIVILEGES p{};p.PrivilegeCount=1;
        if(!LookupPrivilegeValueW(nullptr,SE_DEBUG_NAME,&p.Privileges[0].Luid)){error=GetLastError();CloseHandle(token);return false;}
        p.Privileges[0].Attributes=attributes;SetLastError(ERROR_SUCCESS);
        TOKEN_PRIVILEGES previous{};DWORD returned=0;
        BOOL ok=AdjustTokenPrivileges(token,FALSE,&p,sizeof previous,&previous,&returned);DWORD status=GetLastError();CloseHandle(token);
        if(ok&&status==ERROR_SUCCESS&&!initialDebugAttributes)initialDebugAttributes=previous.PrivilegeCount?previous.Privileges[0].Attributes:attributes;
        error=status;return ok && status==ERROR_SUCCESS;
    }
    Module module(int pid)override{return firstWindowsModule(pid);}
    bool query(Address h,Address at,Region& out)override{
        MEMORY_BASIC_INFORMATION m{};auto count=VirtualQueryEx(handle(h),reinterpret_cast<LPCVOID>(at),&m,sizeof m);
        if(!count){error=GetLastError();return false;}
        out={reinterpret_cast<Address>(m.BaseAddress),m.RegionSize,m.State,m.Protect,m.Type};return true;
    }
    Address allocate(Address h,Address at,std::uint32_t size,std::uint32_t kind,std::uint32_t protection)override{
        void* value=VirtualAllocEx(handle(h),reinterpret_cast<LPVOID>(at),size,kind,protection);
        if(!value)error=GetLastError();return reinterpret_cast<Address>(value);
    }
    bool release(Address h,Address at,Address size,std::uint32_t kind)override{return outcome(VirtualFreeEx(handle(h),reinterpret_cast<LPVOID>(at),static_cast<SIZE_T>(size),kind));}
    bool protect(Address h,Address at,std::size_t size,std::uint32_t protection,std::uint32_t& previous)override{
        DWORD old=0;BOOL ok=VirtualProtectEx(handle(h),reinterpret_cast<LPVOID>(at),size,protection,&old);previous=old;return outcome(ok);
    }
    bool read(Address h,Address at,std::uint8_t* data,std::size_t size,std::size_t& count)override{
        SIZE_T transferred=0;BOOL ok=ReadProcessMemory(handle(h),reinterpret_cast<LPCVOID>(at),data,size,&transferred);count=transferred;return outcome(ok);
    }
    bool write(Address h,Address at,const Bytes& data,std::size_t& count)override{
        SIZE_T transferred=0;BOOL ok=WriteProcessMemory(handle(h),reinterpret_cast<LPVOID>(at),data.data(),data.size(),&transferred);count=transferred;return outcome(ok);
    }
    bool flush(Address h,Address at,std::size_t size)override{return outcome(FlushInstructionCache(handle(h),reinterpret_cast<LPCVOID>(at),size));}
    void close()override{
        if(initialDebugAttributes){DWORD original=*initialDebugAttributes;debugPrivilege(original);initialDebugAttributes.reset();}
        for(HANDLE h:handles)CloseHandle(h);handles.clear();
    }
    unsigned lastError()const override{return error.load();}
};
static std::atomic<unsigned> instanceCount{0};
std::unique_ptr<ProcessMemory> makeWindowsProcessMemory(){++instanceCount;return std::make_unique<WindowsProcessMemory>();}
unsigned windowsBackendInstances(){return instanceCount.load();}
}
