#include "VehicleMock.h"
#include <iostream>
#include <set>
int main(){
    unsigned checks=0,failed=0;auto ck=[&](bool ok,const char* name){++checks;if(!ok){++failed;std::cerr<<name<<'\n';}};
    for(unsigned id:{5u,6u,7u})for(unsigned scenario=0;scenario<3;++scenario){
        auto owned=std::make_unique<vehicle::Mock>();auto* m=owned.get();
        for(auto off:{0x1ce0u,0x1ce4u,0x1ce8u,0x1cecu,0x1cf0u,0x1cf4u,0x1cf8u})m->putf(vehicle::Mock::Owner+off,.25f);
        m->put(vehicle::Mock::Owner+0x13c0,2,4);
        vehicle::Session s(std::move(owned));s.begin(false);s.confirm();
        if(scenario==1)m->put(vehicle::Mock::Base+0x43e63b0,0,1);
        if(scenario==2)m->put(vehicle::Mock::manager()+0xc2c,2,4);
        const bool applied=s.action(id,0);
        if(scenario){ck(!applied&&m->writes==0,"source or generation mismatch has zero writes");continue;}
        ck(applied,"condition route applies");
        std::set<std::uint64_t> expected;
        if(id==5)for(auto off:{0x1cecu,0x1cf0u,0x1cf4u,0x1cf8u})expected.insert(vehicle::Mock::Owner+off);
        if(id==6)for(auto off:{0x1ce8u,0x13c0u})expected.insert(vehicle::Mock::Owner+off);
        if(id==7)expected.insert(vehicle::Mock::Owner+0x1ce4);
        ck(m->writeLog.size()==expected.size(),"exact current-build field count");
        for(const auto& w:m->writeLog){ck(expected.erase(w.address)==1,"only intended current-build field");ck(w.after==vehicle::Bytes(4,0),"four zero bytes only");}
        ck(expected.empty(),"all intended fields handled");
        vehicle::Bytes before;m->inspect(vehicle::Mock::Owner+0x1ce0,before,4);ck(vehicle::f(before,0)==.25f,"obsolete radiator field untouched");
        const auto n=m->writes;ck(s.action(id,0)&&m->writes==n,"OFF never restores consumed condition state");
        s.poll(true);ck(m->writes==n,"OFF prevents maintenance");
    }
    std::cout<<"ConditionRoute checks="<<checks<<" failed="<<failed<<'\n';return failed?1:0;
}
