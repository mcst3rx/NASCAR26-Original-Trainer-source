#include "CareerMock.h"
#include <iostream>
int main(){unsigned checks=0,failed=0;auto check=[&](bool b,const char* s){++checks;if(!b){++failed;std::cerr<<s<<'\n';}};
    auto m=std::make_unique<career::Mock>();auto* p=m.get();career::Session s(std::move(m));s.begin(false);
    check(s.ready(),"reciprocal owner resolves");check(p->writes==0,"binding read only");
    check(s.action(1,33815)&&s.active(1),"money enable");check(s.action(2,9)&&s.active(2),"work enable");check(s.action(3,1949)&&s.active(3),"rep enable concurrent");
    check(s.active(1)&&s.active(2)&&s.active(3)&&p->writes==3,"independent three resource states");
    career::Bytes b;p->inspect(career::Mock::Money+0x50,b,8);check(career::d(b,0)==33815&&career::d(b,4)==0,"four-byte Money write preserves upper adjacent bytes");
    check(s.action(2,0)&&!s.active(2)&&s.active(1)&&s.active(3),"WP off independent");p->inspect(career::Mock::Work+0x50,b,4);check(career::d(b,0)==9,"off retains edited value");
    s.disconnect();check(!p->live&&!s.active(1)&&!s.active(3),"disconnect stops all no restore invention");
    s.begin(false);check(s.ready(),"rebind");check(!s.action(1,1000000000u)&&p->writes==3,"overflow bound refuses");
    p->put(career::Mock::Owner+0x110,0);check(!s.action(1,1)&&p->writes==3&&!s.ready(),"owner break refuses");p->put(career::Mock::Owner+0x110,career::Mock::Money);
    s.begin(false);p->put(career::Mock::Money+0x18,12345);check(!s.action(1,1)&&p->writes==3,"same address reused object identity refuses");
    s.begin(false);p->denied=true;check(!s.action(1,1)&&!s.active(1),"access denial no active state");p->denied=false;
    s.begin(false);p->bytes[career::Mock::Base+0x4c0c010]=0;check(!s.action(3,1),"getter guard mismatch refuses");p->bytes[career::Mock::Base+0x4c0c010]=career::Getter[0];
    p->complete=false;s.begin(false);check(!s.ready(),"partial scan refuses");p->complete=true;
    s.begin(false);p->live=false;s.poll();check(!s.ready()&&!s.active(1),"target exit invalidates");
    // Distinct legitimate work owners cannot be selected by order.
    p->live=true;constexpr std::uint64_t Wo=0x710000,W=0x710200;
    for(unsigned n=0;n<0x140;++n){p->bytes[Wo+n]=p->bytes[career::Mock::WorkOwner+n];p->bytes[W+n]=p->bytes[career::Mock::Work+n];}
    p->put(Wo+0xd0,W);p->put(W+0x20,Wo);p->put(W+0x50,12,4);
    s.begin(false);unsigned before=p->writes;check(s.ready(),"WP ambiguity does not block Money REP");check(!s.action(2,99)&&p->writes==before,"unmatched visible WP refuses");
    check(s.action(2,9)&&!s.active(2)&&p->writes==before,"WP first press uniquely binds existing amount without writing");
    check(s.action(2,10)&&s.active(2)&&p->writes==before+1,"WP second press edits selected owner");
    s.disconnect();p->put(W+0x50,10,4);s.begin(false);before=p->writes;check(!s.action(2,10)&&p->writes==before,"equal WP among owners refuses");
    s.disconnect();p->good=false;s.begin(false);check(!s.ready(),"build identity failure refuses");
    std::cout<<"Career regression checks="<<checks<<" failed="<<failed<<'\n';return failed?1:0;
}
