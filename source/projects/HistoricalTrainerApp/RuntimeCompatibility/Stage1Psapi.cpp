#include "Stage1Psapi.h"
#include <psapi.h>
#include <filesystem>
#include <limits>
#include <stdexcept>
namespace app {
static std::runtime_error failed(const char* operation){return std::runtime_error(std::string(operation)+" failed, Win32="+std::to_string(GetLastError()));}
ReadOnlyModule discoverReadOnlyModule(historical::Address process){
    HANDLE h=reinterpret_cast<HANDLE>(process);std::vector<HMODULE> list(256);DWORD needed=0;bool complete=false;
    for(unsigned retry=0;retry<3;++retry){
        if(!K32EnumProcessModulesEx(h,list.data(),static_cast<DWORD>(list.size()*sizeof(HMODULE)),&needed,LIST_MODULES_ALL))throw failed("K32EnumProcessModulesEx");
        if(needed&&needed<=list.size()*sizeof(HMODULE)&&needed%sizeof(HMODULE)==0){complete=true;break;}
        if(needed>1024*1024)throw std::runtime_error("Unreasonable module list size; Stage 1 stopped.");
        list.resize(needed/sizeof(HMODULE)+32);
    }
    if(!complete)throw std::runtime_error("Module list changed repeatedly or was empty; Stage 1 stopped.");
    MODULEINFO info{};if(!K32GetModuleInformation(h,list[0],&info,sizeof info))throw failed("K32GetModuleInformation");
    wchar_t modulePath[32768]{},imagePath[32768]{};
    DWORD size=32768;DWORD copied=K32GetModuleFileNameExW(h,list[0],modulePath,32768);
    if(!copied||copied>=32767)throw failed("K32GetModuleFileNameExW");
    if(!QueryFullProcessImageNameW(h,0,imagePath,&size))throw failed("QueryFullProcessImageNameW");
    if(CompareStringOrdinal(modulePath,-1,imagePath,-1,TRUE)!=CSTR_EQUAL||_wcsicmp(std::filesystem::path(modulePath).filename().c_str(),L"NASCAR25_Steam-Win64-Shipping.exe"))throw std::runtime_error("First module does not match target process image.");
    if(!info.lpBaseOfDll||!info.SizeOfImage||info.SizeOfImage>static_cast<DWORD>(std::numeric_limits<std::int32_t>::max()))throw std::runtime_error("Invalid target module bounds.");
    IMAGE_DOS_HEADER dos{};SIZE_T count=0;
    if(!ReadProcessMemory(h,info.lpBaseOfDll,&dos,sizeof dos,&count)||count!=sizeof dos)throw failed("ReadProcessMemory(DOS header)");
    if(dos.e_magic!=IMAGE_DOS_SIGNATURE||dos.e_lfanew<0||static_cast<unsigned>(dos.e_lfanew)>info.SizeOfImage||sizeof(IMAGE_NT_HEADERS64)>info.SizeOfImage-static_cast<unsigned>(dos.e_lfanew))throw std::runtime_error("Invalid live DOS header bounds.");
    IMAGE_NT_HEADERS64 nt{};
    if(!ReadProcessMemory(h,static_cast<const char*>(info.lpBaseOfDll)+dos.e_lfanew,&nt,sizeof nt,&count)||count!=sizeof nt)throw failed("ReadProcessMemory(PE header)");
    if(nt.Signature!=IMAGE_NT_SIGNATURE||nt.FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64||nt.OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR64_MAGIC||nt.OptionalHeader.SizeOfImage!=info.SizeOfImage)throw std::runtime_error("Live x64 PE identity/SizeOfImage mismatch.");
    return {{reinterpret_cast<historical::Address>(info.lpBaseOfDll),static_cast<std::int32_t>(info.SizeOfImage)},modulePath,needed/static_cast<unsigned>(sizeof(HMODULE))};
}
}
