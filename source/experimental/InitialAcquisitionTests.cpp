#include "VehicleMock.h"
#include "CompleteRead.h"
#include <iostream>
int main(){unsigned checks=0,failed=0;auto ck=[&](bool ok,const char* name){++checks;if(!ok){++failed;std::cerr<<name<<'\n';}};
std::atomic_bool cancel=false;batch::Bytes out;unsigned calls=0;
auto normal=[&](std::uint64_t at,batch::Bytes& b,std::size_t n){++calls;b.resize(n);for(std::size_t i=0;i<n;++i)b[i]=static_cast<unsigned char>(at+i);return true;};
ck(batch::completeRead(0x10000,8192,out,cancel,normal)&&out.size()==8192&&calls==1,"single complete bulk read");
calls=0;auto fallback=[&](std::uint64_t at,batch::Bytes& b,std::size_t n){if(n>4096){++calls;b.assign(3,0);return false;}return normal(at,b,n);};
ck(batch::completeRead(0x10000,8192,out,cancel,fallback)&&calls==3&&out.size()==8192,"failed bulk recovered only with complete page reads");
ck(out[0]==0&&out[4095]==255&&out[4096]==0,"fallback preserves byte order and boundaries");
calls=0;ck(batch::completeRead(0x10008,8192,out,cancel,fallback)&&calls==4,"unaligned start covers every page tail");
auto failure=[&](std::uint64_t at,batch::Bytes& b,std::size_t n){if(n>4096||at==0x11000){b.assign(4,0);return false;}return normal(at,b,n);};
ck(!batch::completeRead(0x10000,8192,out,cancel,failure)&&out.empty(),"unreadable page fails closed with no partial buffer");
auto shortRead=[](std::uint64_t,batch::Bytes& b,std::size_t n){b.resize(n-1);return true;};
ck(!batch::completeRead(0x10000,8192,out,cancel,shortRead)&&out.empty(),"short success cannot become complete scan");
cancel=true;calls=0;ck(!batch::completeRead(0x10000,8192,out,cancel,normal)&&calls==0,"cancellation before reads");cancel=false;
auto cancelled=[&](std::uint64_t at,batch::Bytes& b,std::size_t n){if(n>4096)return false;normal(at,b,n);cancel=true;return true;};
ck(!batch::completeRead(0x10000,8192,out,cancel,cancelled)&&out.empty(),"mid-read cancellation discards buffer");
auto m=std::make_unique<vehicle::Mock>();auto* p=m.get();vehicle::Session s(std::move(m));
ck(!s.requestPersistent(15,0)&&!s.active(15),"pulse cannot enter persistent queue");
ck(!s.requestPersistent(11,10000)&&!s.active(11),"invalid editor does not create pending intent");
p->blockScan=true;s.begin(true);while(!p->scanEntered)std::this_thread::yield();
ck(s.requestPersistent(8,0)&&s.requestPersistent(11,130),"initial worker accepts independent pending preferences");
ck(p->writes==0&&!s.applied(8)&&!s.applied(11),"no initial writes while scan runs");
ck(s.action(8,0)&&!s.active(8),"OFF cancels initial request during worker");
p->blockScan=false;while(s.busy())s.poll(true);
ck(s.ready()&&!s.confirmed()&&p->writes==0,"ready unconfirmed remains read-only");s.confirm();s.poll(true);
ck(s.applied(11)&&!s.applied(8)&&s.preferenceValue(11)==130,"confirm applies retained Grip only");
ck(s.disconnect(),"initial test exact Grip restore");
p->populate();p->complete=false;s.requestPersistent(8,0);s.begin(false);s.poll(true);
ck(!s.ready()&&s.active(8)&&!s.applied(8),"incomplete scan keeps intent without binding");unsigned w=p->writes;
p->complete=true;s.poll(true);ck(s.ready()&&!s.confirmed()&&p->writes==w,"complete retry still waits for first confirmation");
s.cancelUnconfirmed();s.confirm();s.poll(true);ck(!s.active(8)&&p->writes==w,"declined confirmation clears pending intent");s.disconnect();
p->populate();p->scanEntered=false;p->blockScan=true;s.begin(true);while(!p->scanEntered)std::this_thread::yield();s.requestPersistent(8,0);
ck(s.disconnect()&&!s.active(8),"Disconnect cancels initial blocked worker");p->blockScan=false;s.poll(true);ck(p->writes==w,"no delayed initial writes after Disconnect");
p->populate();p->put(vehicle::Mock::provider()+0x30,0);s.requestPersistent(8,0);s.begin(false);
ck(!s.ready()&&p->writes==w,"wrong owner remains rejected");s.disconnect();p->populate();p->populate(0x900000,0xa00000,0xb00000);s.begin(false);
ck(!s.ready(),"two registered candidates still fail ambiguous");s.disconnect();
std::cout<<"InitialAcquisition tests checks="<<checks<<" failed="<<failed<<'\n';return failed?1:0;}
