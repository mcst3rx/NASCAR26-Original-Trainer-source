#include "VehicleMock.h"
#include "FuelLifecycle.h"
#include <iostream>
struct CleanupMemory:batch::Memory {
    bool live=false,neutral=false;unsigned installs=0,removes=0;
    batch::Result next{true,false,"restored"};
    bool connect(std::string&)override{live=true;return true;}
    bool alive()const override{return live;}
    batch::Result install(const batch::Target&,std::uint32_t)override{++installs;neutral=false;return {true,false,"installed"};}
    batch::Result remove()override{++removes;neutral=next.neutralVerified||next.ok;return next;}
    batch::Result arm()override{return {false,false,"forbidden"};}
    bool pending()override{return false;}void close()override{live=false;}
};
int main(){unsigned checks=0,failures=0;auto ck=[&](bool ok,const char* n){++checks;if(!ok){++failures;std::cerr<<n<<'\n';}};
    for(unsigned scenario=0;scenario<8;++scenario){
        auto memory=std::make_unique<vehicle::Mock>();auto* vm=memory.get();vehicle::Session player(std::move(memory));CleanupMemory* backend=nullptr;
        batch::Fleet fleet([&]{auto b=std::make_unique<CleanupMemory>();backend=b.get();return b;});fleet.connect();
        auto time=std::chrono::steady_clock::time_point{};vehicle::FuelLifecycle fuel(player,fleet,[&]{return time;});
        player.begin(false);player.confirm();ck(fuel.toggle()&&fuel.applied(),"initial active Fuel");
        backend->next={false,false,"OpenThread 87; absent in fresh census",n26::CleanupDisposition::DeferredNoPatch,true};
        if(scenario==1)backend->next={false,false,"OpenThread error=5",n26::CleanupDisposition::None,true};
        if(scenario==2)backend->next={false,true,"source write/resume uncertain",n26::CleanupDisposition::DeferredNoPatch,true};
        if(scenario==3)backend->next.neutralVerified=false;
        // Same numerical object addresses, new session reset: old hook must retire.
        vm->put(vehicle::Mock::manager()+0xc2c,2,4);vm->put(vehicle::Mock::manager()+0x800,2,4);player.poll(true);
        fuel.poll();ck(!fuel.applied(),"retired generation never reports ACTIVE");ck(backend->removes==1,"one cleanup attempt");
        if(scenario>=1&&scenario<=3){
            ck(fuel.faulted(),"denial, uncertainty, or unverified neutral state latches ERROR");
            for(unsigned j=0;j<10;++j){time+=std::chrono::seconds(1);fuel.poll();}
            ck(backend->removes==1,"no automatic retry for disallowed outcome");
            continue;
        }
        ck(!fuel.faulted()&&fuel.status.find("WAITING")!=std::string::npos,"verified no-patch cleanup remains WAITING");
        ck(!fleet.active(4)&&fleet.owns(4),"neutral hook ownership retained without ACTIVE");
        fuel.poll();ck(backend->removes==1,"no busy-loop retry");
        if(scenario==4){
            for(unsigned j=0;j<3;++j){time+=std::chrono::milliseconds(250);fuel.poll();}
            ck(fuel.faulted()&&backend->removes==4,"three bounded deferrals then ERROR");
            time+=std::chrono::seconds(1);fuel.poll();ck(backend->removes==4,"exhausted budget does not retry");continue;
        }
        if(scenario==5){fuel.cancel();backend->next={true,false,"restored"};ck(fleet.disconnect(),"Disconnect cleans owned neutral source");
            // The factory object was retired by disconnect; no stale callback or pointer use.
            time+=std::chrono::seconds(1);fuel.poll();ck(!fuel.wanted()&&!fuel.applied(),"Disconnect cannot re-enable Fuel");continue;
        }
        if(scenario==6){fuel.toggle();ck(!fuel.wanted(),"OFF cancels preference while cleanup waits");}
        backend->next={true,false,"source restored"};time+=std::chrono::milliseconds(250);fuel.poll();
        ck(!fuel.faulted()&&!fleet.owns(4)&&backend->removes==2,"cleanup restored exactly on next eligible attempt");
        if(scenario==7){backend->live=false;fleet.poll();}
        player.poll(true);player.poll(true);fuel.poll();
        if(scenario==6)ck(!fuel.applied()&&backend->installs==1,"OFF prevents retained activation");
        else if(scenario==0)ck(fuel.applied()&&backend->installs==2,"fresh generation automatically applies retained Fuel intent");
    }
    std::cout<<"FuelCleanup checks="<<checks<<" failed="<<failures<<'\n';return failures?1:0;
}
