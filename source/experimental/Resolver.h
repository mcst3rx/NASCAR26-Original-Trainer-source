#pragma once
#include <cstdint>
#include <vector>
#include <string>
#include <algorithm>
#include <cstring>
namespace resolve26 {
using Bytes=std::vector<unsigned char>;
struct Recipe {
    std::uint64_t key;const char* name;Bytes bytes,mask;
    // 0 code, 1 RIP-derived readonly type, 2 readonly vtable via known method slot.
    unsigned kind=0,offset=0,disp=0,length=0,slot=0;
};
inline bool matches(const Bytes& actual,const Recipe& r){
    if(actual.size()!=r.bytes.size()||r.mask.size()!=r.bytes.size()||r.bytes.empty())return false;
    for(std::size_t i=0;i<actual.size();++i)if((actual[i]&r.mask[i])!=(r.bytes[i]&r.mask[i]))return false;
    return true;
}
inline std::vector<std::size_t> find(const Bytes& data,const Recipe& r){
    std::vector<std::size_t> found;
    if(r.bytes.empty()||r.mask.size()!=r.bytes.size()||data.size()<r.bytes.size())return found;
    // Anchor on the longest fully literal span; verify the entire masked signature.
    std::size_t best=0,count=0,start=0,run=0;
    for(std::size_t i=0;i<=r.mask.size();++i){if(i<r.mask.size()&&r.mask[i]==255){if(!run)start=i;++run;}else{if(run>count){best=start;count=run;}run=0;}}
    if(count<8)return found;
    auto cursor=data.begin();
    while(cursor!=data.end()){
        auto hit=std::search(cursor,data.end(),r.bytes.begin()+best,r.bytes.begin()+best+count);if(hit==data.end())break;
        auto n=static_cast<std::size_t>(hit-data.begin());cursor=hit+1;if(n<best||n-best+r.bytes.size()>data.size())continue;
        n-=best;bool ok=true;for(std::size_t i=0;i<r.bytes.size();++i)if((data[n+i]&r.mask[i])!=(r.bytes[i]&r.mask[i])){ok=false;break;}
        if(ok){found.push_back(n);if(found.size()>32)break;}
    }return found;
}
}
