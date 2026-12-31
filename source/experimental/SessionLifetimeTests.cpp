#include "SessionLifetime.h"
#include <iostream>
int main(){unsigned checks=0,failed=0;auto check=[&](bool value,const char* name){++checks;if(!value){++failed;std::cerr<<name<<'\n';}};
    driving::Lifetime s;driving::Evidence e{{1,2,3,4,5},true,true,true};
    auto ticket=s.begin();check(s.acquired(ticket,e),"validated acquisition");check(!s.enable(11,e),"no write before confirmation");check(s.confirm(e),"confirm fresh generation");
    check(s.enable(8,e)&&s.enable(11,e),"independent persistent controls");auto saved=e.identity;
    auto next=e;next.identity.generation=6;check(!s.writesAllowed(next)&&!s.active(8)&&!s.active(11),"same-address new session invalidates all features");
    check(!s.mayRestore(saved,next),"never restore previous Grip baseline into new generation");
    auto newer=s.begin();check(!s.acquired(ticket,e),"stale asynchronous acquisition cannot win");check(s.acquired(newer,next)&&s.confirm(next),"new generation reacquired");check(!s.active(11),"enabled state never inherited");
    for(unsigned kind=0;kind<5;++kind){auto replacement=next;if(kind==0)++replacement.identity.processCreation;if(kind==1)++replacement.identity.session;if(kind==2)++replacement.identity.localParticipant;if(kind==3)++replacement.identity.vehicle;if(kind==4)replacement.localPlayer=false;
        check(!s.writesAllowed(replacement),"process/session/player/vehicle/ownership change closes writes");auto t=s.begin();s.acquired(t,next);s.confirm(next);}
    auto absent=next;absent.currentSession=false;check(!s.writesAllowed(absent),"menu/no session invalidates");
    auto unknown=next;unknown.identity.generation=0;auto t=s.begin();check(!s.acquired(t,unknown),"unproven generation refuses");
    unknown=next;unknown.localPlayer=false;t=s.begin();check(!s.acquired(t,unknown),"offline-style structure without local proof refuses");
    check(!driving::Lifetime::mayMutateOpponent(false,false,false,true),"not-local does not imply AI");
    check(!driving::Lifetime::mayMutateOpponent(true,true,false,true),"human opponents excluded");
    check(!driving::Lifetime::mayMutateOpponent(true,false,true,true),"local vehicle excluded");
    check(!driving::Lifetime::mayMutateOpponent(true,false,false,false),"stale AI excluded");
    check(driving::Lifetime::mayMutateOpponent(true,false,false,true),"only proven current AI eligible");
    check(s.mayRestore(saved,e),"restore allowed only for still-proven original lifetime");
    std::cout<<"Session lifetime policy checks="<<checks<<" failed="<<failed<<"; synthetic evidence only\n";return failed?1:0;
}
