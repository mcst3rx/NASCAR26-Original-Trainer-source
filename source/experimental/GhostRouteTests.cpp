#include "VehicleMock.h"
#include <iostream>
int main(){unsigned checks=0,failed=0;auto ck=[&](bool ok,const char* n){++checks;if(!ok){++failed;std::cerr<<n<<'\n';}};
    for(unsigned scenario=0;scenario<7;++scenario){
        auto mem=std::make_unique<vehicle::Mock>();auto* m=mem.get();
        m->putBytes(vehicle::Mock::Base+0xf260100,ghost::Set);m->putBytes(vehicle::Mock::Base+0xf260200,ghost::Clear);
        m->put(vehicle::Mock::Owner+0x2318,9,4);vehicle::Session s(std::move(mem));s.begin(false);s.confirm();
        if(scenario==1)m->put(vehicle::Mock::Base+0xf260100,0,1);
        if(scenario==2)m->denied=true;
        if(scenario==3)m->put(vehicle::Mock::provider()+0x800+0x70,vehicle::Mock::Owner+8);
        bool on=s.action(20,0);
        if(scenario>=1&&scenario<=3){ck(!on&&m->writes==0,"source, access or ownership failure cannot write");continue;}
        ck(on&&s.active(20)&&s.applied(20),"Ghost explicit ON installs guarded maintenance");
        vehicle::Bytes b;m->inspect(vehicle::Mock::Owner+0x2318,b,4);ck(career::d(b,0)==0x29,"other flag bits preserved");
        ck(m->writes==1,"one bounded four-byte operation");s.poll(true);ck(m->writes==1,"already-owned value does not cause a write");
        if(scenario==4){
            m->put(vehicle::Mock::manager()+0xc2c,2,4);m->put(vehicle::Mock::manager()+0x800,2,4);s.poll(true);
            ck(!s.applied(20)&&s.active(20)&&m->writes==1,"generation retirement discards old target without restoration");
            s.action(20,0);s.poll(true);s.poll(true);ck(!s.active(20)&&m->writes==1,"OFF cancels reacquisition preference");continue;
        }
        if(scenario==5){
            m->put(vehicle::Mock::Owner+0x2318,1,4);m->denied=true;s.poll(true);ck(s.faulted(20)&&!s.applied(20),"maintenance refusal cannot stay ACTIVE");
            auto count=m->writes;s.poll(true);ck(count==m->writes,"latched failure does not retry");continue;
        }
        if(scenario==6){
            auto count=m->writes;s.disconnect();ck(m->writes==count&&!s.active(20),"Disconnect never clears unknown game state");continue;
        }
        ck(s.action(20,0)&&!s.active(20)&&m->writes==1,"OFF stops future maintenance without invented restoration");
        m->put(vehicle::Mock::Owner+0x2318,1,4);s.poll(true);ck(m->writes==1,"OFF permits native flag clearing");
    }
    std::cout<<"GhostRoute checks="<<checks<<" failed="<<failed<<'\n';return failed?1:0;
}
