#pragma once
#include <cstdint>
#include <array>

// Policy only: the native resolver must supply independently validated session/local
// evidence. Mode strings, vehicle addresses and movement are not proof tokens.
namespace driving {
enum class State { Unbound, Acquiring, AwaitingConfirmation, Bound, Retired, Blocked };
struct Identity {
    std::uint64_t processCreation=0,session=0,generation=0,localParticipant=0,vehicle=0;
    bool operator==(const Identity& x)const{return processCreation==x.processCreation&&session==x.session&&generation==x.generation&&localParticipant==x.localParticipant&&vehicle==x.vehicle;}
    bool complete()const{return processCreation&&session&&generation&&localParticipant&&vehicle;}
};
struct Evidence {
    Identity identity;
    bool currentSession=false,localPlayer=false,structure=false;
    bool valid()const{return identity.complete()&&currentSession&&localPlayer&&structure;}
};
class Lifetime {
    State state_=State::Unbound;Identity binding_{};std::uint64_t ticket_=0;
    std::array<bool,19> active_{};
    void stop(){active_.fill(false);}
public:
    State state()const{return state_;}const Identity& identity()const{return binding_;}
    std::uint64_t begin(){stop();binding_={};state_=State::Acquiring;return ++ticket_;}
    bool acquired(std::uint64_t ticket,const Evidence& e){
        if(ticket!=ticket_||state_!=State::Acquiring)return false;
        if(!e.valid()){stop();state_=State::Blocked;return false;}
        binding_=e.identity;state_=State::AwaitingConfirmation;return true;
    }
    bool confirm(const Evidence& fresh){
        if(state_!=State::AwaitingConfirmation||!fresh.valid()||!(fresh.identity==binding_)){invalidate();return false;}
        state_=State::Bound;return true;
    }
    bool observe(const Evidence& fresh){
        if(state_!=State::Bound)return false;
        if(!fresh.valid()||!(fresh.identity==binding_)){invalidate();return false;}return true;
    }
    void invalidate(){stop();++ticket_;state_=State::Retired;}
    bool writesAllowed(const Evidence& fresh){return observe(fresh);}
    bool enable(unsigned id,const Evidence& fresh){if(id>=active_.size()||!writesAllowed(fresh))return false;active_[id]=true;return true;}
    bool active(unsigned id)const{return id<active_.size()&&active_[id];}
    bool mayRestore(const Identity& saved,const Evidence& fresh)const{return fresh.valid()&&saved==fresh.identity;}
    // Positive AI classification is mandatory. Non-local is not synonymous with AI.
    static bool mayMutateOpponent(bool positiveAI,bool human,bool local,bool currentMember){return positiveAI&&!human&&!local&&currentMember;}
};
}
