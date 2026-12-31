#include "MockProcessMemory.h"
#include <algorithm>
#include <cstring>
#include <stdexcept>
#include <thread>
#include <chrono>
namespace app {
using namespace historical;
static Bytes concrete(const std::string& aob){Bytes b;for(auto p:parsePattern(aob))b.push_back(std::uint8_t(p.value|(0x42&~p.mask)));return b;}
MockProcessMemory::MockProcessMemory(){
    blocks.emplace(Base,Block{Bytes(0x20000,0xcc),0x20,0x1000000,false});
    unsigned index=0;
    for(const auto& hook:Hooks){Address at=Base+0x1000+(index++)*0x400;sources[hook.slot]=at+(hook.slot==11?21:0);seed(at,concrete(hook.aob));seed(sources[hook.slot],hook.restore);}
    sources[12]=Base+0x10000+1;seed(sources[12]-1,concrete(PrerequisiteAob12));seed(sources[12],PrerequisiteRestore12);
    sources[13]=Base+0x11000+3;seed(sources[13]-3,concrete(PrerequisiteAob13));seed(sources[13],PrerequisiteRestore13);
}
void MockProcessMemory::seed(Address at,const Bytes& b){
    std::lock_guard<std::recursive_mutex> lock(mutex);auto it=blocks.upper_bound(at);if(it==blocks.begin())throw std::runtime_error("mock seed outside memory");--it;
    auto offset=at-it->first;if(offset>it->second.bytes.size()||b.size()>it->second.bytes.size()-offset)throw std::runtime_error("mock seed extent");
    std::copy(b.begin(),b.end(),it->second.bytes.begin()+static_cast<std::ptrdiff_t>(offset));
}
Bytes MockProcessMemory::inspect(Address at,std::size_t size)const{
    std::lock_guard<std::recursive_mutex> lock(mutex);auto it=blocks.upper_bound(at);if(it==blocks.begin())return {};--it;
    auto offset=at-it->first;if(offset>it->second.bytes.size()||size>it->second.bytes.size()-offset)return {};
    return Bytes(it->second.bytes.begin()+static_cast<std::ptrdiff_t>(offset),it->second.bytes.begin()+static_cast<std::ptrdiff_t>(offset+size));
}
std::uint32_t MockProcessMemory::word(Address at)const{auto b=inspect(at,4);if(b.size()!=4)throw std::runtime_error("mock word unavailable");std::uint32_t value=0;std::memcpy(&value,b.data(),4);return value;}
Address MockProcessMemory::addAllocation(Address at,unsigned size){std::lock_guard<std::recursive_mutex> lock(mutex);blocks[at]={Bytes(size,0),0x40,0x20000,true};return at;}
void MockProcessMemory::duplicatePattern(int slot){
    const auto& hook=hookFor(slot);seed(Base+0x1a000,concrete(hook.aob));seed(Base+0x1a000+(slot==11?21:0),hook.restore);
}
SystemInfo MockProcessMemory::systemInfo(){return {0x10000,0x80000000,0x10000};}
std::vector<Process> MockProcessMemory::processes(){std::lock_guard<std::recursive_mutex> lock(mutex);return present?std::vector<Process>{{pid,"NASCAR25_Steam-Win64-Shipping"}}:std::vector<Process>{};}
Address MockProcessMemory::open(std::uint32_t,bool,int){std::lock_guard<std::recursive_mutex> lock(mutex);opened=!failOpen;return opened?Handle:0;}
bool MockProcessMemory::alive(Address h){std::lock_guard<std::recursive_mutex> lock(mutex);return opened&&!exited&&h==Handle;}
Module MockProcessMemory::module(int){return missingModule?Module{0,0}:Module{Base,0x20000};}
bool MockProcessMemory::query(Address,Address at,Region& r){
    std::lock_guard<std::recursive_mutex> lock(mutex);if(at>=0x80000000)return false;
    auto next=blocks.upper_bound(at);Address lower=0x10000;
    if(next!=blocks.begin()){
        auto previous=std::prev(next);Address end=previous->first+previous->second.bytes.size();
        if(at<end){r={previous->first,previous->second.bytes.size(),0x1000,previous->second.protect,previous->second.type};return true;}lower=end;
    }
    Address upper=next==blocks.end()?0x80000000:next->first;
    r={lower,upper-lower,0x10000,1,0};return true;
}
Address MockProcessMemory::allocate(Address,Address at,std::uint32_t size,std::uint32_t,std::uint32_t){
    std::lock_guard<std::recursive_mutex> lock(mutex);++allocationsAttempted;if(failAllocation)return 0;
    if(forcedAllocation)return addAllocation(forcedAllocation,size);
    if(!at){at=0x20000000;while(blocks.find(at)!=blocks.end())at+=0x10000;}
    Region region{};if(!query(Handle,at,region)||region.state!=0x10000||at%0x10000||at+size>region.base+region.size)return 0;
    return addAllocation(at,size);
}
bool MockProcessMemory::release(Address,Address at,Address,std::uint32_t){
    std::lock_guard<std::recursive_mutex> lock(mutex);releases.push_back(at);if(failingRelease.count(at))return false;
    auto it=blocks.find(at);if(it==blocks.end()||!it->second.allocation)return false;blocks.erase(it);return true;
}
bool MockProcessMemory::protect(Address,Address at,std::size_t size,std::uint32_t p,std::uint32_t& old){
    std::lock_guard<std::recursive_mutex> lock(mutex);if(failingProtect.count(at))return false;
    auto it=blocks.upper_bound(at);if(it==blocks.begin())return false;--it;auto offset=at-it->first;
    if(offset>it->second.bytes.size()||size>it->second.bytes.size()-offset)return false;old=it->second.protect;it->second.protect=p;return true;
}
bool MockProcessMemory::read(Address h,Address at,std::uint8_t* target,std::size_t size,std::size_t& count){
    if(at==Base && scanDelayMs){scanReadEntered=true;std::this_thread::sleep_for(std::chrono::milliseconds(scanDelayMs));}
    std::lock_guard<std::recursive_mutex> lock(mutex);count=0;if(!alive(h)||failingReads.count(at))return false;
    auto bytes=inspect(at,size);if(bytes.size()!=size)return false;
    std::copy(bytes.begin(),bytes.end(),target);count=size;return true;
}
bool MockProcessMemory::write(Address h,Address at,const Bytes& bytes,std::size_t& count){
    std::lock_guard<std::recursive_mutex> lock(mutex);count=0;
    bool valid=alive(h)&&inspect(at,bytes.size()).size()==bytes.size();bool fail=failingWrites[at]>0;
    if(fail)--failingWrites[at];
    if(valid){count=fail?bytes.size()/2:bytes.size();seed(at,Bytes(bytes.begin(),bytes.begin()+static_cast<std::ptrdiff_t>(count)));}
    writes.push_back({at,bytes,valid&&!fail,count});return valid&&!fail;
}
}
