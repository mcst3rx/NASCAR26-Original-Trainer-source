// Research executable only. No hook, redirect, NOP change, register change or game write.
// Reuses file hashing/discovery helpers, never invokes mutation APIs from that backend.
#include "BatchWindows.cpp"
#include <iostream>
#include <iomanip>
static std::uint64_t u64(const unsigned char* p){std::uint64_t x=0;std::memcpy(&x,p,8);return x;}
static float f32(const unsigned char* p){float x=0;std::memcpy(&x,p,4);return x;}
int main(int argc,char** argv){
    if(argc!=2)return 2;std::filesystem::path dest(argv[1]);if(std::filesystem::exists(dest))return 3;
    std::ofstream out(dest);if(!out)return 4;
    batch::Handle snapshot(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0));PROCESSENTRY32W e{};e.dwSize=sizeof e;std::vector<DWORD> ids;
    BOOL more=Process32FirstW(snapshot.h,&e);if(!more)return 5;do{if(!_wcsicmp(e.szExeFile,L"NASCAR26_Steam-Win64-Shipping.exe"))ids.push_back(e.th32ProcessID);}while(Process32NextW(snapshot.h,&e));
    if(GetLastError()!=ERROR_NO_MORE_FILES||ids.size()!=1)return 6;
    batch::Handle process(OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ,FALSE,ids[0]));if(!process.h)return 7;
    wchar_t path[32768]{};DWORD len=32768,n=0;HMODULE module=nullptr;MODULEINFO info{};
    if(!QueryFullProcessImageNameW(process.h,0,path,&len)||batch::hash(path)!=n26::BuildHash||!EnumProcessModules(process.h,&module,sizeof module,&n)||!GetModuleInformation(process.h,module,&info,sizeof info)||info.SizeOfImage!=202682368)return 8;
    auto born=batch::creation(process.h),base=reinterpret_cast<std::uint64_t>(info.lpBaseOfDll);
    out<<"{\"pid\":"<<ids[0]<<",\"creation\":\""<<born<<"\",\"module_base\":\"0x"<<std::hex<<base<<std::dec<<"\",\"sha256\":\""<<n26::BuildHash<<"\",\"writes\":0,\"scope\":\"Layout candidates only; NOT selected player tires\",\"records\":[";
    unsigned found=0;std::uint64_t total=0,thermal=0,triples=0;bool complete=true;const auto start=GetTickCount64();
    for(std::uint64_t at=0x10000;at<0x7fffffff0000ull;){
        MEMORY_BASIC_INFORMATION m{};if(!VirtualQueryEx(process.h,reinterpret_cast<void*>(at),&m,sizeof m)){if(GetLastError()!=ERROR_INVALID_PARAMETER)complete=false;break;}
        auto begin=reinterpret_cast<std::uint64_t>(m.BaseAddress),end=begin+m.RegionSize;if(end<=at){complete=false;break;}at=end;
        const auto protect=m.Protect&0xff;
        if(m.State!=MEM_COMMIT||(m.Protect&PAGE_GUARD)||(protect!=PAGE_READWRITE&&protect!=PAGE_WRITECOPY&&protect!=PAGE_EXECUTE_READWRITE&&protect!=PAGE_EXECUTE_WRITECOPY))continue;
        for(auto pos=begin;pos<end;){
            if(total>12ull*1024*1024*1024||GetTickCount64()-start>90000||found>=1024){complete=false;break;}
            auto step=(std::min)(std::uint64_t(1024*1024),end-pos);auto length=(std::min)(step+0x420,end-pos);std::vector<unsigned char> bytes(static_cast<std::size_t>(length));SIZE_T got=0;
            if(!ReadProcessMemory(process.h,reinterpret_cast<void*>(pos),bytes.data(),bytes.size(),&got)||got!=bytes.size()){complete=false;pos+=step;continue;}total+=got;
            for(std::size_t i=0;i<step&&i+0x420<=bytes.size();i+=4){
                const auto p=bytes.data()+i;
                // Predicates derive from the actual captured RDI and mapped member use.
                // No candidate is accepted as a player object merely by satisfying these.
                auto a=f32(p+0x358),b=f32(p+0x370),c=f32(p+0x388),grip=f32(p+0x3a0),wear=f32(p+0x40c);
                if(!(a>=250&&a<=500))continue;++thermal;
                if(!(b>=250&&b<=500&&c>=250&&c<=500&&std::fabs(a-b)<50&&std::fabs(b-c)<50))continue;++triples;
                if(!(grip>=0&&grip<=2&&wear>=0&&wear<=1.0001f))continue;
                if(found++)out<<',';out<<"{\"address\":\"0x"<<std::hex<<(pos+i)<<std::dec<<"\",\"header_qword\":"<<u64(p)<<",\"thermal\":["<<std::setprecision(9)<<a<<','<<b<<','<<c<<"],\"grip\":"<<grip<<",\"wear\":"<<wear<<",\"hex\":\"";
                const char* digit="0123456789abcdef";for(unsigned k=0;k<0x420;++k)out<<digit[p[k]>>4]<<digit[p[k]&15];out<<"\"}";
                if(found>=1024)break;
            }pos+=step;
        }
        if(total>12ull*1024*1024*1024||GetTickCount64()-start>90000||found>=1024)break;
    }
    DWORD exit=0;bool alive=GetExitCodeProcess(process.h,&exit)&&exit==STILL_ACTIVE&&batch::creation(process.h)==born;
    out<<"],\"thermal_stage\":"<<thermal<<",\"triple_stage\":"<<triples<<",\"candidate_count\":"<<found<<",\"bytes_read\":"<<total<<",\"elapsed_ms\":"<<(GetTickCount64()-start)<<",\"coverage_complete\":"<<(complete?"true":"false")<<",\"alive\":"<<(alive?"true":"false")<<"}\n";
    std::cout<<"Data-only tire layout scan candidates="<<found<<" bytes="<<total<<" complete="<<complete<<" alive="<<alive<<'\n';return alive?0:9;
}
