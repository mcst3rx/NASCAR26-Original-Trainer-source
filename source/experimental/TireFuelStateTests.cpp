#include "VehicleMock.h"
#include "FuelLifecycle.h"
#include <iostream>
struct FuelStateMock:batch::Memory {
 bool live=false,armed=false;unsigned& installs;unsigned& removes;
 FuelStateMock(unsigned& i,unsigned& r):installs(i),removes(r){}
 bool connect(std::string&)override{live=true;return true;}bool alive()const override{return live;}
 batch::Result install(const batch::Target& t,std::uint32_t)override{if(t.id!=4)return {false,false,"Unexpected target"};++installs;armed=true;return {true,false,"Installed"};}
 batch::Result remove()override{++removes;armed=false;return {true,false,"Restored"};}
 batch::Result arm()override{return {false,false,"No pulse"};}bool pending()override{return false;}void close()override{live=false;}
};
int main(){unsigned count=0,failed=0;auto ck=[&](bool ok,const char* name){++count;if(!ok){++failed;std::cerr<<name<<'\n';}};
using batch::DataOutcome;using batch::classifyDataWrite;auto full=vehicle::scalar(1),wear=vehicle::scalar(.9999f);
ck(classifyDataWrite(true,4,full,true,full).result.ok,"exact verified write");
ck(classifyDataWrite(false,0,full,true,full).outcome==DataOutcome::WriteFailed,"failed API not promoted by later matching value");
ck(classifyDataWrite(true,2,full,true,full).outcome==DataOutcome::WriteFailed,"short write stays failure");
ck(classifyDataWrite(true,4,full,false,{}).outcome==DataOutcome::ReadbackUnavailable,"read failure separate from value change");
ck(classifyDataWrite(true,4,full,true,wear).outcome==DataOutcome::ReadbackChanged,"full write with changed readable state classified separately");
ck(!classifyDataWrite(true,4,full,true,wear).result.ok,"changed readback alone never reports success");
auto memory=std::make_unique<vehicle::Mock>();auto* m=memory.get();vehicle::Session s(std::move(memory));unsigned installs=0,removes=0;
batch::Fleet fleet([&]{return std::make_unique<FuelStateMock>(installs,removes);});fleet.connect();vehicle::FuelLifecycle fuel(s,fleet);
s.begin(false);s.confirm();ck(s.action(11,130)&&s.action(8,0)&&fuel.toggle(),"three controls initially active");
auto field=vehicle::Mock::Owner+0x168+2*0x478+0x39c;m->detailAddress=field;
auto tick=[&]{s.poll(true);fuel.poll();};
auto inject=[&](DataOutcome outcome,unsigned n=1){m->detailOutcome=outcome;m->detailRemaining=n;m->putBytes(field,wear);};
unsigned savedRemoves=removes;
inject(DataOutcome::ReadbackChanged);tick();
ck(s.current()&&!s.writeStateBlocked(),"tire readback result cannot poison valid ownership");
ck(s.active(8)&&!s.applied(8)&&!s.faulted(8),"recoverable cycle is WAITING not false ACTIVE or ERROR");
ck(fuel.applied()&&removes==savedRemoves,"Fuel not restored for unrelated tire readback change");
ck(s.applied(11)&&!s.faulted(11),"Grip maintained independently");
tick();ck(s.applied(8)&&!s.faulted(8),"complete next tire cycle clears WAITING and becomes ACTIVE");
vehicle::Bytes b;m->inspect(field,b,4);ck(b==full,"recovery produces fresh tread value");
bool recovered=false;for(auto& a:m->audit)if(a.find("tire_maintenance_recovered")!=std::string::npos)recovered=true;ck(recovered,"recovery logged");
inject(DataOutcome::CompareChanged);tick();ck(!s.faulted(8)&&!s.applied(8)&&fuel.applied(),"pre-write race handled without global fault");tick();ck(s.applied(8),"pre-write race recovered");
m->detailObserved=full;inject(DataOutcome::CompareChanged);tick();ck(!s.applied(8),"concurrent desired value still awaits full-cycle verification");
tick();ck(s.applied(8)&&s.status.find("WAITING")==std::string::npos,"already-fresh recovery clears stale waiting text even without another write");m->detailObserved=wear;

inject(DataOutcome::ReadbackChanged,4);for(unsigned i=0;i<4;++i)tick();
ck(s.faulted(8)&&!s.applied(8)&&s.active(8),"repeated mismatch exhausts bounded retries and stays ERROR");
unsigned writes=m->writes;tick();ck(m->writes==writes,"latched tire error does not retry indefinitely");ck(fuel.applied()&&s.applied(11)&&removes==savedRemoves,"latched tire error isolated from valid Fuel and Grip");
s.action(8,0);s.action(8,0);ck(s.applied(8)&&!s.faulted(8),"explicit OFF ON clears only own prior fault");
inject(DataOutcome::WriteFailed);tick();ck(s.faulted(8)&&!s.applied(8)&&fuel.applied(),"real write failure stays Tire ERROR without stopping valid Fuel");
writes=m->writes;tick();ck(m->writes==writes,"real failure does not auto retry");s.action(8,0);s.action(8,0);
inject(DataOutcome::ReadbackUnavailable);tick();ck(s.faulted(8)&&fuel.applied(),"unreadable readback stays error no suppressed failure");s.action(8,0);s.action(8,0);
inject(DataOutcome::ReadbackChanged);tick();ck(!s.applied(8),"pending retry established");s.action(8,0);writes=m->writes;tick();ck(!s.active(8)&&m->writes==writes,"OFF cancels pending retry");
s.action(8,0);inject(DataOutcome::ReadbackChanged);tick();fuel.cancel();ck(s.disconnect()&&fleet.disconnect(),"Disconnect cancels retry and restores active features");writes=m->writes;tick();ck(m->writes==writes&&!s.active(8),"no post-disconnect tire retry");
m->populate();s.begin(false);s.confirm();s.action(11,130);s.action(8,0);fleet.connect();fuel.toggle();inject(DataOutcome::ReadbackChanged);m->changeGenerationOnDetail=true;savedRemoves=removes;tick();
ck(!s.ready()&&!fuel.applied()&&removes>savedRemoves,"real same-address generation change still retires Fuel");ck(s.active(8)&&s.active(11)&&fuel.wanted(),"generation retirement retains intent");
m->changeGenerationOnDetail=false;fuel.cancel();s.disconnect();fleet.disconnect();m->populate();s.begin(false);s.confirm();s.action(8,0);fleet.connect();fuel.toggle();
m->putBytes(vehicle::Mock::Base+0x444ee07,vehicle::Bytes(100,0));writes=m->writes;tick();ck(s.faulted(8)&&m->writes==writes,"broken Tire source guard blocks maintenance writes");
fuel.cancel();s.disconnect();fleet.disconnect();m->populate();
const auto* tireSource=batch::target(8);m->putBytes(vehicle::Mock::Base+tireSource->guardRva,tireSource->guard);
m->putBytes(vehicle::Mock::Base+0x444ee0f,{0xf3,0x0f,0x5d,0x97,0x0c,4,0,0,0xf3,0x0f,0x11,0x97,0x0c,4,0,0});
s.begin(false);s.confirm();ck(s.action(11,130),"Grip guard restored after independent source-failure test");fleet.connect();fuel.toggle();m->putf(vehicle::Mock::Owner+0x168+0x3b0,2.0f);tick();
ck(!fuel.applied()&&fuel.status.find("BLOCKED")!=std::string::npos,"shared Grip uncertainty still blocks Fuel with explicit reason not WAITING");
fuel.cancel();s.disconnect();fleet.disconnect();std::cout<<"TireFuelState tests checks="<<count<<" failed="<<failed<<'\n';return failed?1:0;}
