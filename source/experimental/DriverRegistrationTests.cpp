#include "DriverRegistration.h"
#include <map>
#include <iostream>
#include <stdexcept>
struct Fixture:batch::Memory {
    static constexpr std::uint64_t Base=0x140000000,Owner=0x500000,Provider=0x600000,Context=0x700000,Registry=0x800000,Controls=0x900000,Primary=0xa00000,Secondary=0xb00000,Manager=0xc00000;
    std::map<std::uint64_t,unsigned char> data;bool live=true,changeRevision=false;unsigned revisionReads=0,writes=0;
    void put(std::uint64_t a,std::uint64_t v,unsigned n=8){for(unsigned i=0;i<n;++i)data[a+i]=static_cast<unsigned char>(v>>(i*8));}
    Fixture(){
        for(auto a:{Owner,Provider,Context,Registry,Controls,Primary,Secondary,Manager})for(unsigned i=0;i<0x140;++i)data[a+i]=0;
        put(Owner,Base+0x87c8450);put(Owner+0x130,1,4);put(Owner+0x134,2,4);put(Owner+0x98,Manager);put(Owner+0x2468,Provider);
        put(Provider,Base+0x87cb888);put(Provider+8,Context);put(Provider+0x10,Controls);put(Provider+0x28,2,4);put(Provider+0x30,Owner);put(Provider+0x38,Secondary);put(Provider+0x40,Primary);put(Provider+0x48,Primary);
        put(Context,Manager);put(Context+0x18,Registry);put(Registry,Base+0x87cbac0);put(Registry+0x70,Provider);
        put(Controls,Base+0x87c6df0);put(Controls+0x18,Owner);
        put(Primary,Base+0x87cb940);put(Primary+8,Context);put(Primary+0x10,Provider);put(Primary+0x70,Owner);put(Primary+0x78,Controls);
        put(Secondary,Base+0x87c60b8);put(Manager,Base+0x87cae30);put(Manager+0xc2c,15,4);put(Manager+0x800,15,4);
    }
    bool connect(std::string&)override{return live;}bool alive()const override{return live;}void close()override{live=false;}
    batch::Result install(const batch::Target&,std::uint32_t)override{++writes;return {false,false,"Forbidden in read-only test"};}
    batch::Result remove()override{++writes;return {false,false,"Forbidden"};}batch::Result arm()override{++writes;return {false,false,"Forbidden"};}bool pending()override{return false;}
    std::uint64_t moduleBase()const override{return Base;}
    bool inspect(std::uint64_t a,batch::Bytes& out,std::size_t n)override{
        out.clear();if(!live)return false;
        if(a==Manager+0xc2c&&changeRevision&&++revisionReads==2)put(a,16,4);
        for(std::size_t i=0;i<n;++i){auto p=data.find(a+i);if(p==data.end())return false;out.push_back(p->second);}return true;
    }
};
int main(){unsigned checks=0;auto ck=[&](bool b){++checks;if(!b)throw std::runtime_error("Registration check "+std::to_string(checks));};
    {Fixture m;driving::Registration r;ck(driving::readRegistration(m,m.Owner,r));ck(r.index==2&&r.primaryActive);ck(r.timeSetRevision==15);ck(m.writes==0);
     auto before=r;m.put(m.Manager+0xc2c,17,4);m.put(m.Manager+0x800,17,4);ck(driving::readRegistration(m,m.Owner,r));ck(!(r==before));ck(r.owner==before.owner&&r.provider==before.provider);}
    {Fixture m;driving::Registration r;m.put(m.Provider+0x48,m.Secondary);ck(driving::readRegistration(m,m.Owner,r));ck(!r.primaryActive&&r.primaryDriver==m.Primary);ck(m.writes==0);}
    for(auto mutation:{0,1,2,3,4,5,6,7,8,9}){Fixture m;driving::Registration r;
        switch(mutation){
        case 0:m.put(m.Registry+0x70,0);break;
        case 1:m.put(m.Provider+0x28,4,4);break;
        case 2:m.put(m.Controls+0x18,m.Owner+8);break;
        case 3:m.put(m.Primary+0x70,m.Owner+8);break;
        case 4:m.put(m.Provider+0x48,m.Primary+8);break;
        case 5:m.put(m.Context,m.Manager+8);break;
        case 6:m.put(m.Owner+0x134,1,4);break;
        case 7:m.put(m.Provider,m.Base+0x87c60b8);break;
        case 8:m.changeRevision=true;break;
        case 9:m.live=false;break;
        }ck(!driving::readRegistration(m,m.Owner,r));ck(m.writes==0);
    }
    std::cout<<checks<<" checks PASS; read-only registration fixtures; no Online or all-mode proof\n";
}
