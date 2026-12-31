#pragma once
#include "Career.h"
#include <map>
namespace career {
class Mock final:public batch::Memory {
public:
    static constexpr std::uint64_t Base=0x140000000,Owner=0x500000,Money=0x600000,Rep=0x600100,WorkOwner=0x700000,Work=0x700200;
    bool live=false,good=true,complete=true,denied=false,duplicate=false;unsigned writes=0;
    std::map<std::uint64_t,unsigned char> bytes;
    void put(std::uint64_t a,std::uint64_t value,unsigned n=8){for(unsigned i=0;i<n;++i)bytes[a+i]=static_cast<unsigned char>(value>>(i*8));}
    Mock(){
        for(auto a:{Owner,Money,Rep,WorkOwner,Work})for(unsigned n=0;n<0x140;++n)bytes[a+n]=0;
        put(Owner,Base+0x8a28168);put(Owner+0x110,Money);put(Owner+0x120,Rep);
        for(auto a:{Money,Rep}){put(a,Base+0x8a32a78);put(a+0x20,Owner);put(a+0x48,Base+0x8a32d80);}
        put(Money+0x40,Base+0x8a32d58);put(Rep+0x40,Base+0x8a32dc0);put(Money+0x50,33805,4);put(Rep+0x50,1948,4);
        put(WorkOwner,Base+0x8a2b638);put(WorkOwner+0x20,Owner);put(WorkOwner+0xc8,Money);put(WorkOwner+0xd0,Work);
        put(Work,Base+0x8a32de8);put(Work+0x20,WorkOwner);put(Work+0x40,Base+0x8a330c8);put(Work+0x48,Base+0x8a330f0);put(Work+0x50,8,4);
        for(unsigned n=0;n<Getter.size();++n)bytes[Base+0x4c0c010+n]=Getter[n];
    }
    bool connect(std::string& s)override{live=good;s="Career mock";return live;}
    bool alive()const override{return live;}
    bool verifyData(std::string&)override{return live&&good;}
    void close()override{live=false;}
    batch::Result install(const batch::Target&,std::uint32_t)override{return {false,false,"No hooks in Career mock"};}
    batch::Result remove()override{return {true,false,"No hooks"};}
    batch::Result arm()override{return {false,false,"No arming"};}
    bool pending()override{return false;}
    std::uint64_t moduleBase()const override{return Base;}
    bool inspect(std::uint64_t a,Bytes& out,std::size_t n)override{out.clear();if(!live)return false;for(std::size_t k=0;k<n;++k){auto p=bytes.find(a+k);if(p==bytes.end())return false;out.push_back(p->second);}return true;}
    bool dataScan64(std::uint64_t pattern,std::vector<std::uint64_t>& out,const std::atomic_bool& cancel,std::string&)override{
        out.clear();if(!complete||cancel)return false;
        for(auto p:bytes)if(p.first%8==0){Bytes b;if(inspect(p.first,b,8)&&q(b,0)==pattern)out.push_back(p.first);}return true;
    }
    batch::Result compareData(std::uint64_t a,const Bytes& before,const Bytes& after)override{Bytes b;if(denied||before.size()!=after.size()||!inspect(a,b,before.size())||b!=before)return {false,false,"Refused"};for(std::size_t i=0;i<after.size();++i)bytes[a+i]=after[i];++writes;return {true,false,"Written"};}
    batch::Result compareData32(std::uint64_t a,std::uint32_t before,std::uint32_t after)override{Bytes b;if(denied||!inspect(a,b,4)||d(b,0)!=before)return {false,false,"Refused"};put(a,after,4);++writes;return {true,false,"Written"};}
};
}
