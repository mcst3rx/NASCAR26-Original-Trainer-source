#include "VisitSession.h"
#include "VehicleMock.h"
#include <iostream>
using namespace visits;
int main(){unsigned checks=0,failed=0;auto ck=[&](bool b,const char* n){++checks;if(!b){++failed;std::cerr<<n<<'\n';}};
 for(unsigned feature:{15u,16u,17u}){
    auto backend=std::make_unique<vehicle::Mock>();auto* m=backend.get();vehicle::Session v(std::move(backend));v.begin(false);v.confirm();
    m->put(vehicle::Mock::Physics+0x128,0x990000);m->put(0x990000,0);m->putf(0x990004,.001f);
    for(unsigned off:{0xe8u,0xecu,0xf0u})m->putf(vehicle::Mock::Physics+off,30);
    Session s(v);ck(s.action(feature),"production session publishes one action");ck(m->visitPublications==1,"one command publication");
    ck(!s.action(17)&&m->visitPublications==1,"busy refuses second action");s.poll(true);ck(!s.busy(),"native receipt completes coordinator");
    ck(s.disconnect(),"disconnect neutralizes/removes");ck(m->writes==0,"host never writes game momentum or queue");
 }
 {
    auto backend=std::make_unique<vehicle::Mock>();auto* m=backend.get();vehicle::Session v(std::move(backend));v.begin(false);v.confirm();
    m->put(vehicle::Mock::Physics+0x128,0x990000);m->put(0x990000,0);m->putf(0x990004,.001f);m->putf(vehicle::Mock::Physics+0xe8,20);
    Session s(v);m->visitFail=true;ck(!s.action(17)&&s.faulted(),"publication ambiguity UNKNOWN");ck(!s.action(17)&&m->visitPublications==1,"UNKNOWN never republishes");
    ck(s.disconnect()&&m->writes==0,"disconnect has no compensation");
 }
 {
    auto backend=std::make_unique<vehicle::Mock>();auto* m=backend.get();vehicle::Session v(std::move(backend));v.begin(false);v.confirm();vehicle::Binding local;ck(v.visitBinding(local),"fresh local binding");
    auto context=local.registration.context;const std::uint64_t registry=0xb00000,controller=0xb10000,owner=0xc00000,adapter=0xd00000,physics=0xe00000;
    m->populate(owner,adapter,physics);m->put(context+0x28,registry);
    for(unsigned i=0;i<0xc00;++i)m->bytes[registry+i]=0;
    for(unsigned i=0;i<0x100;++i)m->bytes[controller+i]=0;
    m->put(registry+0x758,2,4);m->put(registry+0x760,controller);m->put(registry+0x768,local.registration.secondaryDriver);m->put(registry+0x550+3*8,controller);
    m->put(controller,vehicle::Mock::Base+0x87c60b8);m->put(controller+0x10,context);m->put(controller+0x30,owner);m->put(controller+0x28,3,4);m->put(controller+0x68,0x4941,4);
    m->put(owner+0x2468,controller);m->put(owner+0x130,2,4);m->put(owner+0x138,3,4);m->put(owner+0x98,local.registration.vehicleManager);m->put(owner+0x128,context);
    std::vector<Opponent> ai;ck(opponents(*m,local,ai)&&ai.size()==1,"positive AI and local secondary exclusion");
    for(auto off:{0x10u,0x28u,0x30u,0x68u}){Bytes before;m->inspect(controller+off,before,8);m->put(controller+off,0);bool acquired=opponents(*m,local,ai);ck(off==0x30?!acquired:(acquired&&ai.empty()),"classifier conjunct rejects opponent or refuses unreadable owner");m->putBytes(controller+off,before);}
    Session s(v);ck(s.toggleAi()&&s.active(),"Easy AI host publishes classified table");ck(d(m->visitState,0)==2&&d(m->visitState,64+52)==1&&d(m->visitState,128+52)==0,"local entry distinct from AI");
    m->put(vehicle::Mock::Physics+0x128,0x990000);m->put(0x990000,0);m->putf(0x990004,.001f);m->putf(vehicle::Mock::Physics+0xe8,30);
    ck(s.action(17)&&s.busy(),"AI plus one player action");ck(s.toggleAi()&&!s.active()&&!s.busy()&&!m->visitInstalled,"OFF while pending retires without gameplay compensation");
    ck(s.toggleAi()&&s.active(),"new explicit AI enable reacquires");
    m->put(controller+0x30,local.owner);s.poll(true);ck(!s.active()&&!m->visitInstalled,"changed classifier retires permission");ck(m->writes==0,"classifier never mutates gameplay on host");
 }
 std::cout<<"Visit session checks="<<checks<<" failed="<<failed<<'\n';return failed?1:0;
}
