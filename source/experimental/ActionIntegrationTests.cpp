#include "ActionCoordinator.h"
#include "N26Catalog.h"
#include "../projects/HistoricalTrainerApp/HotkeyManager.h"
#include <iostream>
#include <set>
#include <cstring>
#include <limits>
#include <thread>
int main(){unsigned checks=0,failed=0;auto ck=[&](bool b,const char* s){++checks;if(!b){++failed;std::cerr<<s<<'\n';}};
    using namespace actions;
    Snapshot s;s.generation={123,25401836,2,3,4,5};s.base={100,20,3};s.inverseMass=.001f;s.owned=s.primary=s.sourceValid=s.unique=s.wheels=true;
    std::set<unsigned> keys,ids;unsigned row=0,enabled=0;
    const std::array<unsigned,20> expectedIds={1,2,3,19,4,5,6,7,8,9,10,11,20,12,13,14,15,16,17,18};
    for(const auto& d:n26catalog::Options){ck(d.row==++row,"row order");ck(d.id==expectedIds[row-1],"semantic mapping");ck(keys.insert(d.key).second,"unique key");ck(ids.insert(d.id).second,"unique backend");enabled+=!n26catalog::gated(d.id);}
    ck(enabled==20,"All N26 implementation routes connected");ck(n26catalog::byId(19)->row==4&&n26catalog::byId(20)->row==13,"RD Ghost routing");
    ck(n26catalog::RdWidth==8&&n26catalog::RdOwnerOffset==0xd8&&n26catalog::RdValueOffset==0x50,"RD reference definition only");
    float jump=10000.0f,divisor=1.0049999952316284f;std::uint32_t bits=0;std::memcpy(&bits,&jump,4);ck(bits==n26catalog::JumpBits,"exact jump");std::memcpy(&bits,&divisor,4);ck(bits==n26catalog::EasyAiDivisorBits,"exact AI divisor");
    for(unsigned id:{15u,16u,17u}){auto v=calculate(id,s);ck(v.has_value(),"valid action");for(unsigned i=0;i<3;++i)ck(s.base[i]+(*v)[i]==(id==15?s.base[i]+s.base[i]:id==16?0.0f:s.base[i]+(i==2?10000.0f:0.0f)),"reference result all axes");}
    {auto bad=s;bad.inverseMass=1;ck(!calculate(17,bad),"predicted delta-v bounded");bad=s;bad.main[0]=-0.0f;ck(!calculate(15,bad),"queue requires exact positive zero bytes");bad=s;bad.secondary[2]=-0.0f;ck(!calculate(16,bad),"secondary exact zero bytes");bad=s;bad.generation.provider=0;ck(!calculate(17,bad),"provider generation required");}
    for(unsigned k=0;k<16;++k){auto bad=s;switch(k){case 0:bad.main[0]=1;break;case 1:bad.secondary[2]=1;break;case 2:bad.owned=false;break;case 3:bad.primary=false;break;case 4:bad.unique=false;break;case 5:bad.wheels=false;break;case 6:bad.sourceValid=false;break;case 7:bad.base[1]=std::numeric_limits<float>::infinity();break;case 8:bad.base[2]=std::numeric_limits<float>::quiet_NaN();break;case 9:bad.inverseMass=0;break;case 10:bad.inverseMass=-1;break;case 11:bad.inverseMass=std::numeric_limits<float>::quiet_NaN();break;case 12:bad.generation.processCreation=0;break;case 13:bad.generation.vehicle=0;break;case 14:bad.base={0,0,0};break;case 15:bad.base[0]=1000001;break;}
        ck(!calculate(15,bad),"invalid action refuses");}
    for(unsigned k=0;k<9;++k){Coordinator c;auto id=c.request(15,s.generation);ck(c.validate(id,s),"start validate");auto fresh=s;
        if(k==0)++fresh.generation.processCreation;if(k==1)++fresh.generation.module;if(k==2)++fresh.generation.revision;if(k==3)++fresh.generation.reset;if(k==4)++fresh.generation.vehicle;
        if(k==5)fresh.base[0]+=1;if(k==6)fresh.main[1]=1;if(k==7)fresh.secondary[2]=1;if(k==8)fresh.owned=false;
        ck(!c.beginAttempt(id,fresh),"fresh compare before commit");ck(!c.history()[0].attempted,"zero attempts on refusal");}
    for(auto outcome:{Writer::Match,Writer::ConsumedBeforeReadback,Writer::Failed,Writer::Partial,Writer::Unreadable,Writer::Unexpected,Writer::OwnershipLost,Writer::GenerationChanged}){
        Coordinator c;auto id=c.request(17,s.generation);ck(c.validate(id,s)&&c.beginAttempt(id,s),"one commit marker");ck(!c.beginAttempt(id,s),"no second attempt");
        bool ok=c.finish(id,outcome,s.generation);ck(ok==(outcome==Writer::Match),"backend outcome mapping");
        if(ok){ck(c.history()[0].state==State::PENDING_OBSERVATION,"matching write not gameplay PASS");ck(c.observe(id,s.generation,true,true),"consumption observation");}
        else{ck(c.history()[0].state==State::UNKNOWN,"ambiguous UNKNOWN");auto busy=c.request(15,s.generation);ck(!c.validate(busy,s),"UNKNOWN blocks new request");}
        ck(!c.finish(id,Writer::Match,s.generation),"late duplicate result never upgrades");
    }
    for(auto outcome:{Writer::AccessDenied,Writer::CompareChanged,Writer::ValidationRefused}){Coordinator c;auto id=c.request(15,s.generation);ck(c.refuse(id,"before WPM",outcome),"pre-attempt refusal");ck(!c.history()[0].attempted,"pre-attempt no WPM");}
    for(unsigned phase=0;phase<5;++phase){Coordinator c;auto id=c.request(15,s.generation);if(phase>=1)c.validate(id,s);if(phase>=2)c.beginAttempt(id,s);if(phase>=3)c.finish(id,Writer::Match,s.generation);if(phase>=4)c.observe(id,s.generation,true,true);
        c.disconnect();auto r=c.history()[0];ck(r.state==(phase<2?State::REFUSED:phase<4?State::UNKNOWN:State::COMPLETE),"Disconnect phase classification");ck(!c.beginAttempt(id,s)&&!c.finish(id,Writer::Match,s.generation)&&!c.observe(id,s.generation,true,true),"stale callback retired");
        auto next=c.request(16,s.generation);ck(next!=id&&c.validate(next,s),"new deliberate intent no replay");}
    for(unsigned pair=0;pair<50;++pair){Coordinator c;std::string a,b;std::thread x([&]{a=c.request(15,s.generation);});std::thread y([&]{b=c.request(pair%2?16:17,s.generation);});x.join();y.join();auto h=c.history();unsigned n=0;for(const auto& r:h)n+=r.state==State::REQUESTED;ck(n==1&&a!=b,"simultaneous actions serialize");}
    {Coordinator c;auto held=c.request(15,s.generation,false);ck(!c.validate(held,s),"held repeat refused");auto id=c.request(15,s.generation);ck(c.validate(id,s),"fresh press");auto modal=c.request(17,s.generation);ck(!c.validate(modal,s),"reentrant modal busy");c.beginAttempt(id,s);auto fresh=s.generation;++fresh.reset;ck(!c.finish(id,Writer::Match,fresh)&&c.history()[1].state==State::UNKNOWN,"generation during commit UNKNOWN");}
    // The real registrar gets one key per semantic ID; N25 defaults remain 18.
    std::set<unsigned> installed;app::HotkeyManager h([&](unsigned id,unsigned mods,unsigned){ck(mods==0x4000,"MOD_NOREPEAT");return installed.insert(id).second;},[&](unsigned id){installed.erase(id);});
    ck(!h.install(18,0x4000,0x63),"N25 default count");h.setCount(20);
    for(const auto& d:n26catalog::Options)ck(h.install(d.id-1,0x4000,d.key),"N26 register");
    ck(installed.size()==20,"N26 count");h.setCount(18);ck(installed.empty()&&!h.registered(19),"switch removes all N26 keys");ck(!app::HotkeyManager::optionForMessage(19)&&app::HotkeyManager::optionForMessage(19,20)==20u,"per-game dispatch bounds");
    h.setCount(19);std::set<unsigned> n25keys;
    for(const auto& o:historical::Options){ck(n25keys.insert(o.virtualKey).second,"N25 19 unique keys");ck(h.install(o.number-1,0x4000,o.virtualKey),"N25 19 register");}
    ck(installed.size()==19&&historical::Options[18].virtualKey==0x63&&historical::Options[18].number==19,"RD NUM3 separate semantic ID");
    h.setCount(20);ck(installed.empty(),"19 to20 switching clears all");h.setCount(19);ck(!app::HotkeyManager::optionForMessage(19,19)&&app::HotkeyManager::optionForMessage(18,19)==19u,"19 dispatch bounds");
    std::cout<<"Action/catalog integration checks="<<checks<<" failed="<<failed<<'\n';return failed?1:0;
}
