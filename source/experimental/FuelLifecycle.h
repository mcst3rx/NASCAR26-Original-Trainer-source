#pragma once
#include "Vehicle.h"
#include "Fleet.h"
namespace vehicle {
// UI-thread coordinator. A neutral owned hook is not an ACTIVE feature.
class FuelLifecycle {
    Session& vehicle;batch::Fleet& fleet;
    void report(const std::string& message){if(status!=message){status=message;vehicle.recordStatus("fuel_lifecycle "+message);}}
    bool wanted_=false,fault_=false,cleanupPending_=false;std::uint64_t appliedGeneration_=0;
    unsigned cleanupDeferrals_=0;
    using Clock=std::chrono::steady_clock;
    std::function<Clock::time_point()> now_;
    Clock::time_point retryAt_{};
    static constexpr unsigned MaxCleanupDeferrals=3;
public:
    std::string status;
    FuelLifecycle(Session& v,batch::Fleet& f,std::function<Clock::time_point()> now=[] {return std::chrono::steady_clock::now();}):vehicle(v),fleet(f),now_(std::move(now)){}
    bool wanted()const{return wanted_;}bool faulted()const{return fault_;}
    bool applied()const{return !fault_&&!cleanupPending_&&fleet.active(4);}
    void cancel(){wanted_=false;vehicle.externalDemand(false);appliedGeneration_=0;fault_=cleanupPending_=false;cleanupDeferrals_=0;}
    bool poll(){
        const bool current=vehicle.current();
        if(fault_)return false;
        if(fleet.owns(4)&&(!wanted_||!current||appliedGeneration_!=vehicle.generation()||cleanupPending_)){
            if(cleanupPending_&&now_()<retryAt_)return true;
            if(!fleet.restore(4)){
                const auto result=fleet.cleanupResult(4);
                if(!result.uncertain&&result.neutralVerified&&result.cleanup==n26::CleanupDisposition::DeferredNoPatch&&cleanupDeferrals_<MaxCleanupDeferrals){
                    ++cleanupDeferrals_;cleanupPending_=true;retryAt_=now_()+std::chrono::milliseconds(250);
                    report("Fuel WAITING / neutral hook cleanup deferred after verified thread exit; no source patch attempted ("+std::to_string(cleanupDeferrals_)+"/"+std::to_string(MaxCleanupDeferrals)+"): "+fleet.status);
                    return true;
                }
                fault_=true;report("Fuel restore failed: "+fleet.status);return false;
            }
            appliedGeneration_=0;cleanupPending_=false;cleanupDeferrals_=0;
        }
        if(!fleet.owns(4)){cleanupPending_=false;cleanupDeferrals_=0;}
        if(wanted_&&current&&!fleet.active(4)){
            if(!fleet.action(4,0)){fault_=true;report("Fuel preference ON / resolver or application failed: "+fleet.status);return false;}
            appliedGeneration_=vehicle.generation();report("Fuel ON / applied to validated session generation "+std::to_string(appliedGeneration_));
        }else if(wanted_&&!current)report("Fuel ON / "+std::string(vehicle.writeStateBlocked()?"BLOCKED: ":"WAITING: ")+vehicle.currentUnavailableReason());
        else if(!wanted_)report("Fuel OFF");
        return true;
    }
    bool toggle(){
        wanted_=!wanted_;vehicle.externalDemand(wanted_);
        // OFF always cancels intent, including a pending acquisition. Allow explicit cleanup retry.
        if(!wanted_)fault_=false;
        return poll();
    }
};
}
