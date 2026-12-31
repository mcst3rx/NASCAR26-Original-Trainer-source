#include "ModuleScanner.h"
#include <windows.h>
#include <tlhelp32.h>
#include <limits>
namespace app {
historical::Module firstWindowsModule(int pid){
    HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,static_cast<DWORD>(pid));
    if(snapshot==INVALID_HANDLE_VALUE)return {0,0};
    MODULEENTRY32W entry{};entry.dwSize=sizeof entry;
    bool ok=Module32FirstW(snapshot,&entry)!=FALSE;CloseHandle(snapshot);
    if(!ok || entry.modBaseSize>static_cast<DWORD>(std::numeric_limits<std::int32_t>::max()))return {0,0};
    return {reinterpret_cast<historical::Address>(entry.modBaseAddr),static_cast<std::int32_t>(entry.modBaseSize)};
}
}
