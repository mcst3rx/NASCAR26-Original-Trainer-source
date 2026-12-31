#include "ResolverCatalog.h"
#include <iostream>
int main(){unsigned checks=0,failed=0;auto ck=[&](bool b,const char* why){++checks;if(!b){++failed;std::cerr<<why<<'\n';}};
    for(auto key:{0x8a32a78ull,0x8a32d58ull,0x8a32d80ull,0x8a28168ull,0x8a32dc0ull,0x8a32de8ull,0x8a330f0ull,0x8a2b638ull}){
        const resolve26::Recipe* r=nullptr;for(const auto& x:resolve26::Catalog)if(x.key==key)r=&x;
        ck(r&&r->kind==1,"each Career type has a RIP recipe");if(!r)continue;
        auto raw=r->bytes;resolve26::Bytes image(raw.size()*3+256,0xcc);std::copy(raw.begin(),raw.end(),image.begin()+64);
        ck(resolve26::find(image,*r)==std::vector<std::size_t>{64},"relocated source resolves without old RVA");
        for(std::size_t i=0;i<raw.size();++i)if(!r->mask[i])image[64+i]^=0x5a;
        ck(resolve26::find(image,*r)==std::vector<std::size_t>{64},"relocations can change while instruction semantics stay fixed");
        auto literal=std::find(r->mask.begin(),r->mask.end(),255)-r->mask.begin();image[64+literal]^=1;
        ck(resolve26::find(image,*r).empty(),"changed instruction refuses instead of old RVA fallback");
        std::copy(raw.begin(),raw.end(),image.begin()+64);auto second=128+raw.size();std::copy(raw.begin(),raw.end(),image.begin()+second);
        ck(resolve26::find(image,*r).size()==2,"ambiguous signature returns both; native gate requires exactly one");
        ck(r->offset+r->disp+4<=r->bytes.size()&&r->length==7&&r->disp==3,"RIP decode has bounded displacement and instruction length");
    }
    std::cout<<"Career resolver checks="<<checks<<" failed="<<failed<<'\n';return failed?1:0;
}
