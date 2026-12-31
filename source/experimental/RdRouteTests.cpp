#include "CareerMock.h"
#include <iostream>
int main(){unsigned checks=0,failed=0;auto ck=[&](bool ok,const char* n){++checks;if(!ok){++failed;std::cerr<<n<<'\n';}};
    constexpr std::uint64_t RD=0x710000;
    for(unsigned scenario=0;scenario<11;++scenario){
        auto mem=std::make_unique<career::Mock>();auto* m=mem.get();
        for(unsigned i=0;i<0x68;++i)m->bytes[RD+i]=0;
        m->put(career::Mock::WorkOwner+0xd8,RD);m->put(RD,career::Mock::Base+0x8a32de8);m->put(RD+0x20,career::Mock::WorkOwner);
        m->put(RD+0x40,career::Mock::Base+0x8a330c8);m->put(RD+0x48,career::Mock::Base+0x8a330f0);m->put(RD+0x50,42);
        for(unsigned i=0;i<career::RdGetter.size();++i)m->bytes[career::Mock::Base+0xf260001+i]=career::RdGetter[i];
        if(scenario==1)m->put(career::Mock::WorkOwner+0xd8,career::Mock::Work);
        if(scenario==2)m->put(RD+0x20,career::Mock::Owner);
        if(scenario==3)m->put(RD+0x54,1,4);
        if(scenario==4)m->put(career::Mock::Base+0xf260001,0,1);
        if(scenario==5)m->put(RD+8,1,4);
        if(scenario==6)m->put(RD+0x40,career::Mock::Base+0x8a32dc0);
        const auto original=m->bytes;career::Session s(std::move(mem));s.begin(false);ck(s.ready(),"existing currencies remain ready independent of RD");
        bool select=s.action(19,42);ck(m->writes==0,"RD selection makes zero writes");
        if(scenario>=1&&scenario<=6){ck(!select&&!s.active(19),"wrong alias, owner, width, source, lifetime or type refused");continue;}
        ck(select&&!s.active(19),"first press selects only");
        if(scenario==7)m->put(career::Mock::WorkOwner+0xd8,RD+0x1000);
        if(scenario==8)m->denied=true;
        if(scenario==9)m->put(RD+0x54,2,4);
        bool applied=s.action(19,43);
        if(scenario>=7&&scenario<=9){ck(!applied&&m->writes==0,"pre-write change or denial refuses");continue;}
        ck(applied&&s.active(19)&&m->writes==1,"one RD eight-byte operation");
        career::Bytes b;m->inspect(RD+0x50,b,8);ck(career::q(b,0)==43,"RD QWORD readback");
        for(auto at:{career::Mock::Money+0x50,career::Mock::Work+0x50,career::Mock::Rep+0x50}){
            bool same=true;for(unsigned i=0;i<8;++i)same&=m->bytes[at+i]==original.at(at+i);ck(same,"other currency bytes unchanged");
        }
        ck(s.action(19,0)&&!s.active(19)&&m->writes==1,"OFF stops maintenance without restoration write");
        ck(s.action(1,100)&&s.active(1),"Money route remains independent");
        ck(s.action(2,10)&&s.active(2),"WP route remains independent");
        ck(s.action(19,44)&&s.active(19),"RD selection survives other currency edits");
        s.disconnect();ck(!s.active(19),"Disconnect cancels RD intent");
    }
    std::cout<<"RdRoute checks="<<checks<<" failed="<<failed<<'\n';return failed?1:0;
}
