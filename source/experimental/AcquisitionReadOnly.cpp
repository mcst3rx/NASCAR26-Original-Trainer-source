#include "Vehicle.h"
#include <iostream>
int main(){auto memory=batch::windowsMemory();auto* readOnly=memory.get();vehicle::Session session(std::move(memory));session.begin(false);
std::cout<<"ready="<<session.ready()<<" confirmed="<<session.confirmed()<<" status="<<session.status<<"\n"<<session.diagnostic()<<std::endl;
if(session.ready()){
    auto detail=session.diagnostic();auto owner=std::stoull(detail.substr(detail.find("owner=0x")+8),nullptr,16);driving::Registration r;std::string reason;
    const bool valid=driving::readRegistration(*readOnly,owner,r,&reason);
    std::cout<<"registration_valid="<<valid<<" reason="<<reason<<" owner="<<r.owner<<" provider="<<r.provider<<" context="<<r.context<<" registry="<<r.registry<<" controls="<<r.controls<<" driver="<<r.driver<<" primary="<<r.primaryDriver<<" secondary="<<r.secondaryDriver<<" manager="<<r.vehicleManager<<" index="<<r.index<<" timeSetRevision="<<r.timeSetRevision<<" resetField="<<r.resetField<<" primaryActive="<<r.primaryActive<<std::endl;
    for(unsigned id:{4u,8u,11u}){auto t=batch::target(id);auto resolved=readOnly->address(t->guardRva);std::cout<<"feature="<<id<<" guard="<<resolved<<" source_valid="<<readOnly->sourceMatches(t->guardRva,t->guard)<<std::endl;}
    std::cout<<"fuel_capacity_guard="<<readOnly->sourceMatches(0x43e7080,{})<<std::endl;
    for(unsigned i=0;i<20;++i){std::this_thread::sleep_for(std::chrono::milliseconds(500));session.poll(true);std::cout<<"sample="<<i<<" ready="<<session.ready()<<" status="<<session.status<<"\n"<<session.diagnostic()<<std::endl;}
}
session.disconnect();std::cout<<"read_only=1 confirmation_not_called=1 features_not_requested=1 writes=0\n";return 0;}
