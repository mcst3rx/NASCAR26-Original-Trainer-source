#include "ReadOnly26.h"
#include "ReadOnlyGuards.h"
#include <windows.h>
#include <tlhelp32.h>
#include <bcrypt.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <vector>
#include <chrono>
#include <cstring>
#include <cmath>
#include <algorithm>
namespace ro {
struct Handle{HANDLE h=INVALID_HANDLE_VALUE;~Handle(){if(h&&h!=INVALID_HANDLE_VALUE)CloseHandle(h);}Handle()=default;Handle(const Handle&)=delete;Handle& operator=(const Handle&)=delete;};

static std::string hashFile(const std::wstring& p){
 std::ifstream f(std::filesystem::path(p),std::ios::binary);if(!f)throw std::runtime_error("EXECUTABLE_FILE_UNREADABLE");BCRYPT_ALG_HANDLE alg=nullptr;BCRYPT_HASH_HANDLE hash=nullptr;
 if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0)throw std::runtime_error("SHA256_PROVIDER");
 if(BCryptCreateHash(alg,&hash,nullptr,0,nullptr,0,0)<0){BCryptCloseAlgorithmProvider(alg,0);throw std::runtime_error("SHA256_CREATE");}
 std::array<unsigned char,65536>b{};bool ok=true;while(f){f.read(reinterpret_cast<char*>(b.data()),b.size());auto n=f.gcount();if(n&&BCryptHashData(hash,b.data(),static_cast<ULONG>(n),0)<0){ok=false;break;}}if(!f.eof())ok=false;
 std::array<unsigned char,32>d{};if(BCryptFinishHash(hash,d.data(),static_cast<ULONG>(d.size()),0)<0)ok=false;BCryptDestroyHash(hash);BCryptCloseAlgorithmProvider(alg,0);if(!ok)throw std::runtime_error("SHA256_READ_FAILED");std::ostringstream s;for(auto c:d)s<<std::hex<<std::setfill('0')<<std::setw(2)<<static_cast<unsigned>(c);return s.str();
}
struct WindowsReader:Reader{Handle process;bool alive()override{DWORD code=0;return GetExitCodeProcess(process.h,&code)&&code==STILL_ACTIVE;}
 bool read(uint64_t p,void* b,size_t n)override{SIZE_T got=0;return ReadProcessMemory(process.h,reinterpret_cast<void*>(p),b,n,&got)&&got==n;}
 bool privateRW(uint64_t p,size_t n){MEMORY_BASIC_INFORMATION m{};if(!VirtualQueryEx(process.h,reinterpret_cast<void*>(p),&m,sizeof m))return false;auto lo=reinterpret_cast<uint64_t>(m.BaseAddress);return m.State==MEM_COMMIT&&m.Type==MEM_PRIVATE&&!(m.Protect&PAGE_GUARD)&&(m.Protect==PAGE_READWRITE||m.Protect==PAGE_EXECUTE_READWRITE)&&p>=lo&&n<=m.RegionSize&&p-lo<=m.RegionSize-n;}
};

std::string diagnosticPath(){wchar_t b[MAX_PATH]{};GetTempPathW(MAX_PATH,b);return (std::filesystem::path(b)/L"MCST3RX-Race-Control-readonly.log").string();}
void Session::publish(bool verified,const std::string& detail,unsigned pid){std::lock_guard<std::mutex> l(mutex);bool changed=status.detail!=detail||status.verified!=verified;status.verified=verified;status.detail=detail;status.pid=pid;if(changed){std::ofstream f(diagnosticPath(),std::ios::app);SYSTEMTIME t{};GetSystemTime(&t);f<<t.wYear<<'-'<<t.wMonth<<'-'<<t.wDay<<'T'<<t.wHour<<':'<<t.wMinute<<':'<<t.wSecond<<"Z PID="<<pid<<" verified="<<verified<<" writes=0 "<<detail<<'\n';OutputDebugStringA((detail+"\n").c_str());}}
void Session::start(){stop();cancel=false;{std::lock_guard<std::mutex> l(mutex);status.running=true;}worker=std::thread(&Session::run,this);}
void Session::stop(){cancel=true;if(worker.joinable())worker.join();{std::lock_guard<std::mutex> l(mutex);status.running=false;}publish(false,"Not Connected");}
void Session::run(){unsigned pid=0;try{
 publish(false,"Detecting NASCAR 26 — read-only");Handle snap;snap.h=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);if(snap.h==INVALID_HANDLE_VALUE)throw std::runtime_error("PROCESS_ENUMERATION_FAILED");PROCESSENTRY32W e{};e.dwSize=sizeof e;unsigned count=0;for(BOOL ok=Process32FirstW(snap.h,&e);ok;ok=Process32NextW(snap.h,&e))if(_wcsicmp(e.szExeFile,L"NASCAR26_Steam-Win64-Shipping.exe")==0){pid=e.th32ProcessID;++count;}if(count!=1)throw std::runtime_error(count?"MULTIPLE_NASCAR26_PROCESSES":"NASCAR26_NOT_RUNNING");
 WindowsReader r;r.process.h=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ,FALSE,pid);if(!r.process.h)throw std::runtime_error("READ_ONLY_OPEN_PROCESS_DENIED");wchar_t path[32768]{};DWORD size=32768;if(!QueryFullProcessImageNameW(r.process.h,0,path,&size))throw std::runtime_error("PROCESS_PATH_UNAVAILABLE");
 publish(false,"Verifying executable SHA-256",pid);if(hashFile(path)!=ExpectedHash)throw std::runtime_error("UNSUPPORTED_EXECUTABLE_SHA256");
 auto steam=std::filesystem::path(path);for(int i=0;i<6;++i)steam=steam.parent_path();std::ifstream manifest(steam/L"appmanifest_4883590.acf");std::string manifestText((std::istreambuf_iterator<char>(manifest)),{});auto at=manifestText.find("\"buildid\"");if(at==std::string::npos||!supportedManifest(manifestText))throw std::runtime_error("STEAM_BUILD_ID_NOT_25836882");
 Handle mods;mods.h=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,pid);MODULEENTRY32W m{};m.dwSize=sizeof m;if(mods.h==INVALID_HANDLE_VALUE||!Module32FirstW(mods.h,&m))throw std::runtime_error("MODULE_UNAVAILABLE");if(_wcsicmp(m.szExePath,path)!=0||m.modBaseSize!=202694656)throw std::runtime_error("MODULE_IDENTITY_MISMATCH");r.base=reinterpret_cast<uint64_t>(m.modBaseAddr);
 auto pe=get<uint32_t>(r,r.base+0x3c);if(get<uint16_t>(r,r.base)!=0x5a4d||pe>0x1000||get<uint32_t>(r,r.base+pe)!=0x4550||get<uint16_t>(r,r.base+pe+4)!=0x8664)throw std::runtime_error("ARCHITECTURE_MISMATCH");verifyGuards(r);
 publish(false,"Build 25836882 verified; acquiring manual player (read-only)",pid);std::vector<Binding> found;size_t candidates=0;uint64_t scanned=0,addr=0x10000;auto start=std::chrono::steady_clock::now();
 while(addr<0x7fffffffffff){if(cancel)throw std::runtime_error("CANCELLED");if(std::chrono::steady_clock::now()-start>std::chrono::seconds(90))throw std::runtime_error("ACQUISITION_TIMEOUT_INCOMPLETE_SCAN");MEMORY_BASIC_INFORMATION mi{};if(!VirtualQueryEx(r.process.h,reinterpret_cast<void*>(addr),&mi,sizeof mi)){if(GetLastError()==ERROR_INVALID_PARAMETER)break;throw std::runtime_error("REGION_ENUMERATION_FAILED");}auto lo=reinterpret_cast<uint64_t>(mi.BaseAddress);auto next=lo+mi.RegionSize;if(next<=addr)throw std::runtime_error("REGION_OVERFLOW");
 if(mi.State==MEM_COMMIT&&mi.Type==MEM_PRIVATE&&(mi.Protect==PAGE_READWRITE||mi.Protect==PAGE_EXECUTE_READWRITE)){
 for(uint64_t p=lo;p+8<=next;){if(cancel)throw std::runtime_error("CANCELLED");size_t n=static_cast<size_t>((std::min)(uint64_t(1024*1024),next-p));std::vector<unsigned char>b(n);if(!r.read(p,b.data(),n))throw std::runtime_error("SCAN_READ_FAILED_NO_PARTIAL_SELECTION");scanned+=n;if(scanned>32ull*1024*1024*1024)throw std::runtime_error("SCAN_LIMIT");for(size_t i=0;i+8<=n;i+=4){uint64_t v=0;std::memcpy(&v,b.data()+i,8);if(v==r.base+0x87c97e0){if(++candidates>4096)throw std::runtime_error("CANDIDATE_LIMIT");try{if(!r.privateRW(p+i,0x2470))continue;auto bnd=probe(r,p+i);if(probe(r,p+i)==bnd)found.push_back(bnd);}catch(const std::exception&){}}}if(n<=8)break;p+=n-4;}
 }addr=next;}
 if(found.size()!=1)throw std::runtime_error("MANUAL_PLAYER_NOT_UNIQUE_OR_UNAVAILABLE");auto binding=found[0];if(probe(r,binding.owner())!=binding)throw std::runtime_error("BINDING_CHANGED_AFTER_SCAN");
 while(!cancel){verifyGuards(r);auto before=probe(r,binding.owner());if(before!=binding)throw std::runtime_error("OWNERSHIP_OR_GENERATION_CHANGED_RECONNECT_REQUIRED");float fuel=get<float>(r,binding.owner()+0x22e8);if(!std::isfinite(fuel)||fuel<0)throw std::runtime_error("FUEL_VALUE_INVALID");if(probe(r,binding.owner())!=before)throw std::runtime_error("IDENTITY_CHANGED_DURING_SAMPLE");std::ostringstream detail;detail<<"READ_ONLY_PLAYER_VERIFIED build=25836882 hash="<<ExpectedHash<<" candidates="<<candidates<<" binding=";for(auto v:binding.data)detail<<std::hex<<v<<',';detail<<std::dec<<" fuel="<<fuel<<" gameplay=BLOCKED";publish(true,detail.str(),pid);for(int i=0;i<5&&!cancel;++i)Sleep(100);}
 }catch(const std::exception& e){publish(false,e.what(),pid);}std::lock_guard<std::mutex> l(mutex);status.running=false;}
}
