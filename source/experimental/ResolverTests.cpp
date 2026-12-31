#include "Resolver.h"
#include <iostream>
int main(){unsigned checks=0,failed=0;auto ck=[&](bool b,const char* n){++checks;if(!b){++failed;std::cerr<<n<<'\n';}};
    resolve26::Recipe r{123,"guard",{0x48,0x8b,0x01,0x48,0x8b,0x40,0x20,0x90,0xe8,1,2,3,4,0xc3},{255,255,255,255,255,255,255,255,255,0,0,0,0,255}};
    auto original=r.bytes;resolve26::Bytes image(256,0xcc);std::copy(original.begin(),original.end(),image.begin()+80);
    ck(resolve26::find(image,r)==std::vector<std::size_t>{80},"unknown build scanned by content, not key/RVA");
    image[90]=222;ck(resolve26::find(image,r).size()==1,"relative call displacement may move");
    image[86]=0x24;ck(resolve26::find(image,r).empty(),"member offset changes fail closed");
    std::copy(original.begin(),original.end(),image.begin()+80);std::copy(original.begin(),original.end(),image.begin()+120);ck(resolve26::find(image,r).size()==2,"multiple matches exposed, never first-match selection");
    ck(resolve26::find({},r).empty(),"empty image refused");auto weak=r;weak.mask.assign(weak.mask.size(),0);ck(resolve26::find(image,weak).empty(),"overgeneric signature refused");
    weak=r;weak.mask.pop_back();ck(resolve26::find(image,weak).empty(),"malformed mask refused");
    image.assign(original.begin(),original.end());ck(resolve26::find(image,r)==std::vector<std::size_t>{0},"start and end boundaries supported");
    image.pop_back();ck(resolve26::find(image,r).empty(),"truncated source refused");
    ck(resolve26::matches(original,r),"whole guard validates");original[6]=0;ck(!resolve26::matches(original,r),"field offset not wildcarded");
    std::cout<<"Resolver tests checks="<<checks<<" failed="<<failed<<'\n';return failed?1:0;
}
