#include "VehicleMock.h"
#include "FuelLifecycle.h"
#include <iostream>
struct FuelMock:batch::Memory {
    bool live=false,installed=false;unsigned& installs;unsigned& removes;
    FuelMock(unsigned& i,unsigned& r):installs(i),removes(r){}
    bool connect(std::string&)override{live=true;return true;}bool alive()const override{return live;}
    batch::Result install(const batch::Target& t,std::uint32_t)override{if(t.id!=4)return {false,false,"wrong feature"};++installs;installed=true;return {true,false,"installed"};}
    batch::Result remove()override{++removes;installed=false;return {true,false,"removed"};}
    batch::Result arm()override{return {false,false,"no action rearm"};}bool pending()override{return false;}void close()override{live=false;}
};
int main(){unsigned checks=0,failures=0;auto ck=[&](bool b,const char* n){++checks;if(!b){++failures;std::cerr<<n<<'\n';}};
    auto m=std::make_unique<vehicle::Mock>();auto* p=m.get();vehicle::Session s(std::move(m));
    unsigned installs=0,removes=0;batch::Fleet fleet([&]{return std::make_unique<FuelMock>(installs,removes);});fleet.connect();vehicle::FuelLifecycle fuel(s,fleet);
    s.begin(false);s.confirm();ck(fuel.toggle()&&fuel.wanted()&&fuel.applied(),"Fuel initial intent and application");
    auto revision=[&](unsigned n){p->put(vehicle::Mock::manager()+0xc2c,n,4);p->put(vehicle::Mock::manager()+0x800,n,4);};
    auto tick=[&]{s.poll(true);fuel.poll();};
    auto reset=[&](unsigned n,float baseline){p->populate();revision(n);for(unsigned i=0;i<4;++i)p->putf(vehicle::Mock::Owner+0x168+0x478*i+0x3b0,baseline);};
    // Single persistent feature: same address, distinct generations through all phases.
    for(unsigned phase=2;phase<=4;++phase){auto g=s.generation();unsigned w=p->writes;reset(phase,1.0f);tick();ck(fuel.wanted()&&!fuel.applied()&&!s.ready(),"single preference survives retirement");ck(p->writes==w,"no old-generation restoration");tick();tick();ck(s.confirmed()&&s.generation()>g&&fuel.applied(),"single automatic new-generation application");}
    ck(s.action(11,130)&&s.action(8,0),"multiple persistent ON");
    for(unsigned phase=5;phase<=7;++phase){unsigned w=p->writes;float baseline=1.0f+phase*.1f;reset(phase,baseline);tick();ck(s.active(11)&&s.active(8)&&fuel.wanted()&&!s.applied(11),"multiple preferences remain ON while waiting");ck(p->writes==w,"retirement never writes old baselines");tick();tick();
        vehicle::Bytes b;p->inspect(vehicle::Mock::Owner+0x168+0x3b0,b,4);ck(vehicle::f(b,0)==baseline*1.3f,"Grip fresh baseline times retained 130 percent");ck(s.applied(8)&&s.applied(11)&&fuel.applied(),"all persistent independently reapplied");
    }
    // No reset of Grip input means no defensible fresh baseline: refuse compounding only that feature.
    revision(8);tick();tick();tick();ck(s.active(11)&&s.faulted(11)&&!s.applied(11),"same-address retained modified Grip fails closed");ck(s.applied(8)&&fuel.applied(),"Grip failure does not stop Tire or Fuel");
    // OFF while no target and while an actual worker is blocked.
    reset(9,1.0f);tick();p->complete=false;tick();ck(s.active(8)&&fuel.wanted()&&!s.ready(),"acquisition unavailable preserves intent");
    ck(s.action(8,0)&&s.action(11,0)&&fuel.toggle(),"OFF accepted without binding");p->complete=true;s.begin(false);tick();ck(!s.active(8)&&!s.active(11)&&!fuel.applied(),"late reacquisition cannot replay OFF");
    s.confirm();ck(s.action(8,0)&&fuel.toggle(),"reenable explicitly");reset(10,1.0f);tick();
    p->blockScan=true;s.begin(true);while(!p->scanEntered)std::this_thread::yield();
    ck(s.action(8,0)&&fuel.toggle(),"OFF while asynchronous acquisition is in flight");p->blockScan=false;while(s.busy())s.poll(true);tick();ck(!s.active(8)&&!fuel.applied(),"completed asynchronous worker does not own user intent");
    s.confirm();s.action(8,0);fuel.toggle();reset(11,1.0f);tick();p->blockScan=true;p->scanEntered=false;s.begin(true);while(!p->scanEntered)std::this_thread::yield();
    fuel.cancel();ck(s.disconnect()&&fleet.disconnect(),"Disconnect cancels blocked worker and all preferences");p->blockScan=false;unsigned w=p->writes;for(unsigned i=0;i<5;++i)tick();ck(p->writes==w&&!s.active(8)&&!fuel.wanted(),"no delayed writes after Disconnect");
    p->populate();s.begin(false);s.confirm();ck(!s.action(15,0),"unvalidated pulse refuses without commit");p->putBytes(vehicle::Mock::Physics+0x6c,vehicle::Bytes(12,0));s.action(8,0);reset(12,1.0f);tick();tick();tick();vehicle::Bytes impulse;p->inspect(vehicle::Mock::Physics+0x6c,impulse,12);ck(impulse==vehicle::Bytes(12,0)&&!s.active(15),"pulse never replayed across generation");
    // Changed/ambiguous source and changed process lifetime never silently become writable.
    revision(13);tick();p->putBytes(vehicle::Mock::Base+0x444f146,vehicle::Bytes(16,0));w=p->writes;tick();tick();ck(!s.ready()&&s.active(8)&&p->writes==w,"resolver failure zero invalid writes and retained intent");
    s.disconnect();p->populate();p->putBytes(vehicle::Mock::Base+0x444f146,{0xf3,0x0f,0x10,0x87,0xb0,3,0,0,0xf3,0x0f,0x59,0x87,0xa0,3,0,0});s.begin(false);s.confirm();s.action(8,0);reset(14,1.0f);++p->lifetime;tick();tick();ck(s.ready()&&!s.confirmed()&&!s.applied(8),"new process needs new trust");
    s.disconnect();p->populate();s.begin(false);s.confirm();s.action(11,130);reset(15,2.0f);tick();tick();tick();ck(s.action(11,0),"OFF restores only new-generation baseline");vehicle::Bytes b;p->inspect(vehicle::Mock::Owner+0x168+0x3b0,b,4);ck(vehicle::f(b,0)==2.0f,"new baseline exact restoration");
    ck(s.disconnect(),"before replacement-address case");p->populate();s.begin(false);s.confirm();s.action(11,130);s.action(8,0);
    auto oldOwner=vehicle::Mock::Owner;auto nextOwner=0x900000ull;p->put(vehicle::Mock::provider()+0x30,0);p->populate(nextOwner,0xa00000,0xb00000);
    for(unsigned i=0;i<4;++i)p->putf(nextOwner+0x168+0x478*i+0x3b0,2.0f);
    unsigned saved=p->writes;tick();ck(s.active(11)&&s.active(8)&&p->writes==saved,"replacement retires without old-address write");tick();tick();
    ck(s.applied(11)&&s.applied(8),"replacement automatically reapplies both preferences");p->inspect(nextOwner+0x168+0x3b0,b,4);ck(vehicle::f(b,0)==2.0f*1.3f,"replacement uses own baseline");
    bool oldWrite=false;for(unsigned i=saved;i<p->writeLog.size();++i)if(p->writeLog[i].address>=oldOwner&&p->writeLog[i].address<oldOwner+0x2500)oldWrite=true;ck(!oldWrite,"no stale writes into retired vehicle");
    ck(s.disconnect(),"final cleanup");ck(installs>=7&&removes>=7,"Fuel restored and reapplied through multiple generations");
    std::cout<<"Lifecycle tests checks="<<checks<<" failed="<<failures<<'\n';return failures?1:0;
}
