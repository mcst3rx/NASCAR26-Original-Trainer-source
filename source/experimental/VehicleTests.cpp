#include "VehicleMock.h"
#include <iostream>
int main(){unsigned checks=0,failed=0;auto check=[&](bool b,const char* name){++checks;if(!b){++failed;std::cerr<<name<<'\n';}};
    auto m=std::make_unique<vehicle::Mock>();auto* p=m.get();vehicle::Session s(std::move(m));s.begin(false,false);
    check(s.ready()&&p->writes==0,"read-only structural bind");check(!s.action(11,125)&&p->writes==0,"explicit player confirmation required");s.confirm();
    check(s.action(11,125)&&s.active(11),"grip baseline scale");vehicle::Bytes b;p->inspect(vehicle::Mock::Owner+0x168+0x3b0,b,4);check(vehicle::f(b,0)==1.34375f,"LF coefficient 1.075 x 1.25");
    check(s.action(8,0)&&s.active(8)&&s.active(11),"wear concurrent with Grip");
    for(unsigned i=0;i<4;++i)for(auto o:{0x394u,0x398u,0x39cu,0x40cu,0x410u}){p->inspect(vehicle::Mock::Owner+0x168+0x478*i+o,b,4);check(vehicle::f(b,0)==1,"all tread inputs repaired");}
    check(s.action(5,0)&&s.action(6,0)&&s.action(7,0)&&s.action(9,0)&&s.action(10,90),"all condition controls independent");
    check(s.action(11,0)&&!s.active(11)&&s.active(8),"Grip OFF independent");p->inspect(vehicle::Mock::Owner+0x168+0x3b0,b,4);check(vehicle::f(b,0)==1.075f,"exact Grip baseline restored");
    unsigned pulseWrites=p->writes;
    for(unsigned id:{15u,16u,17u})check(!s.action(id,0)&&!s.active(id)&&p->writes==pulseWrites,"action lifetime gate zero attempts");
    p->putf(vehicle::Mock::Physics+0x74,10000.0f); // Simulate a queue owned by something else.
    check(s.disconnect(),"disconnect without impulse compensation");p->live=true;p->inspect(vehicle::Mock::Physics+0x74,b,4);
    check(vehicle::f(b,0)==10000.0f,"Disconnect never clears a queue");p->putBytes(vehicle::Mock::Physics+0x6c,vehicle::Bytes(12,0));
    s.begin(false,false);s.confirm();check(!s.action(11,301)&&!s.action(10,-1),"editor bounds");unsigned n=p->writes;p->put(vehicle::Mock::Owner+0x168+0x268,123);check(!s.action(8,0)&&p->writes==n,"broken wheel owner refuses");s.disconnect();p->populate();
    s.begin(false,false);s.confirm();p->denied=true;check(!s.action(11,125)&&s.active(11)&&!s.applied(11),"access denied retains preference without applied state");p->denied=false;s.disconnect();
    s.begin(false,false);s.confirm();n=p->writes;p->failWrite=n+3;check(!s.action(11,125)&&s.active(11)&&!s.applied(11),"partial Grip application rolls back");p->inspect(vehicle::Mock::Owner+0x168+0x3b0,b,4);check(vehicle::f(b,0)==1.075f,"first Grip write rolled back");
    s.disconnect();p->complete=false;s.begin(false,false);check(!s.ready(),"incomplete scan refuses");p->complete=true;p->populate(0x900000,0xa00000,0xb00000);s.begin(false,false);check(!s.ready(),"multiple cars never select first");
    s.disconnect();p->bytes.erase(0x900000);s.begin(false,true);check(s.ready()&&!s.staged(),"registered driver binds without motion or Practice prerequisite");s.confirm();check(s.action(11,125),"registered car Grip");
    unsigned count=p->writes;p->put(vehicle::Mock::manager()+0xc2c,2,4);p->put(vehicle::Mock::manager()+0x800,2,4);
    check(!s.action(8,0)&&p->writes==count,"same-address reset rejects gameplay write");
    check(s.disconnect()&&p->writes==count,"expired originals not restored into reset lifetime");
    s.begin(false,true);check(s.ready()&&!s.confirmed()&&!s.active(11),"new generation reacquires with no inherited enable/confirmation");
    s.confirm();check(s.action(8,0),"reacquired registration allows new action");check(s.disconnect(),"new lifetime disconnect");
    p->populate();p->put(vehicle::Mock::provider()+0x48,vehicle::Mock::provider()+0xa00);s.begin(false,true);check(!s.ready(),"pre-start secondary driver waits for manual control");
    p->put(vehicle::Mock::provider()+0x48,vehicle::Mock::provider()+0x800);s.begin(false,true);check(s.ready(),"manual-driver handoff supports Race without Practice");s.confirm();
    p->put(vehicle::Mock::provider()+0x48,vehicle::Mock::provider()+0xa00);count=p->writes;check(!s.action(17,0)&&p->writes==count,"driver control switch rejects pulse");s.disconnect();
    p->populate();s.begin(false,true);s.confirm();check(s.action(11,125),"Grip enabled before ownership test");
    p->put(vehicle::Mock::provider()+0x400+0x60,123);count=p->writes;check(s.disconnect()&&p->writes==count,"unregistered provider retires without stale restore");
    p->populate();p->populate(0x900000,0xa00000,0xb00000);s.begin(false,true);check(!s.ready(),"two registered players refuse ambiguous selection");
    p->put(vehicle::Mock::provider(0x900000),vehicle::Mock::Base+0x87c60b8);s.begin(false,true);check(s.ready(),"nonregistered provider not selected as local");check(p->writes==count,"acquisition never writes");

    s.disconnect();p->good=false;s.begin(false,false);check(!s.ready(),"build mismatch refuses");
    std::cout<<"Vehicle data tests checks="<<checks<<" failed="<<failed<<'\n';return failed?1:0;
}
