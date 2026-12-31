#pragma once
#include "Vehicle.h"
#include <set>
namespace visits {
using batch::Bytes;using career::q;using career::d;
inline void put(Bytes& b,std::size_t off,std::uint64_t v,std::size_t n){for(std::size_t i=0;i<n;++i)b.at(off+i)=static_cast<unsigned char>(v>>(8*i));}
struct Opponent {std::uint64_t owner=0,controller=0,physics=0,adapter=0;bool operator==(const Opponent& b)const{return owner==b.owner&&controller==b.controller&&physics==b.physics&&adapter==b.adapter;}};
inline bool opponents(batch::Memory& m,const vehicle::Binding& local,std::vector<Opponent>& found){
    found.clear();Bytes context,registry,human,after;const auto& r=local.registration;
    if(!m.inspect(r.context,context,0x30)||!m.inspect(q(context,0x28),registry,0xc00)||!m.inspect(r.registry,human,0x80))return false;
    const auto count=d(registry,0x758);if(count>59)return false;
    std::set<std::uint64_t> controllers,physics;
    for(unsigned i=0;i<count;++i){auto controller=q(registry,0x760+8*i);if(!controller||!controllers.insert(controller).second)return false;
        bool excluded=controller==r.primaryDriver||controller==r.secondaryDriver||controller==r.provider;
        for(unsigned h=0;h<4;++h)excluded=excluded||controller==q(human,0x60+h*8);
        if(excluded)continue;
        Bytes c,o,a,p,link;if(!m.inspect(controller,c,0x100))return false;
        auto owner=q(c,0x30);if(owner==local.owner)continue;
        if(q(c,0)!=m.address(0x87c60b8)||q(c,0x10)!=r.context||c[0x68]!='A'||c[0x69]!='I'||c[0x6a]!=0)continue;
        if(!m.inspect(owner,o,0x140)||!m.inspect(owner+0x2468,link,8))return false;
        auto slot=d(c,0x28);if(q(o,0)!=m.address(0x87c8450)||d(o,0x130)!=2||q(o,0x98)!=r.vehicleManager||q(o,0x128)!=r.context||q(link,0)!=controller||slot>=64||slot!=d(o,0x138)||q(registry,0x550+slot*8)!=controller)continue;
        auto adapter=q(o,0x10);if(!m.inspect(adapter,a,0x28)||q(a,0)!=m.address(0x880e848)||q(a,0x10)!=owner+0xa0)return false;
        auto ph=q(a,0x20);if(ph==local.physics||!physics.insert(ph).second||!m.inspect(ph,p,0x140)||q(p,0)!=adapter)return false;
        for(unsigned w=0;w<4;++w){Bytes wheel;auto at=owner+0x168+w*0x478;
            if(!m.inspect(at,wheel,0x270)||d(wheel,0x1e0)!=w||d(wheel,0x260)!=w||q(wheel,0x268)!=owner||q(wheel,0x238)!=0x70737553)return false;}
        found.push_back({owner,controller,ph,adapter});
    }
    return m.inspect(q(context,0x28),after,0xc00)&&after==registry&&m.inspect(r.registry,after,0x80)&&after==human;
}
// Host acquisition owns all graph reads. The leaf consumes only the current call
// object plus this owned table. Refresh detects transitions; it is not a pin and
// does not prove pre-destruction invalidation or eliminate between-poll ABA.
class Session {
    vehicle::Session& vehicle;batch::Memory& memory;vehicle::Binding local;
    std::vector<Opponent> ai;Bytes published;actions::Coordinator coordinator;
    actions::Generation generation;std::string intent;bool installed=false,on=false,unknown=false;
    std::chrono::steady_clock::time_point started{},last{},lastTelemetry{};
    std::vector<std::size_t> auditedTransitions;
    void audit(){auto h=coordinator.history();auditedTransitions.resize(h.size(),0);
        for(std::size_t i=0;i<h.size();++i){const auto& r=h[i];if(auditedTransitions[i]==r.history.size())continue;
            auditedTransitions[i]=r.history.size();memory.recordAudit("visit_intent id="+r.intent+" feature="+std::to_string(r.feature)+" attempted="+std::to_string(r.attempted)+" state="+std::to_string(static_cast<unsigned>(r.state))+" process="+std::to_string(r.generation.processCreation)+" revision="+std::to_string(r.generation.revision)+" reset="+std::to_string(r.generation.reset)+" generation="+std::to_string(r.generation.vehicle)+" outcome="+std::to_string(static_cast<unsigned>(r.writer))+" observation="+r.observation+" reason="+r.reason);}}

    bool binding(){vehicle::Binding current;if(!vehicle.visitBinding(current))return false;
        if(installed&&(current.physics!=local.physics||current.adapter!=local.adapter||!(current.registration==local.registration)||generation.vehicle!=vehicle.generation()))return false;
        local=current;return true;}
    actions::Snapshot snapshot(){actions::Snapshot s;s.generation=generation;Bytes p,mass;
        if(!binding()||!memory.inspect(local.physics,p,0x140)||!memory.inspect(q(p,0x128),mass,8))return s;
        s.owned=s.primary=s.sourceValid=s.unique=s.wheels=true;s.inverseMass=vehicle::f(mass,4);
        for(unsigned i=0;i<3;++i){s.base[i]=vehicle::f(p,0xe8+i*4);s.main[i]=vehicle::f(p,0x6c+i*4);s.secondary[i]=vehicle::f(p,0x9c+i*4);}return s;}
    Bytes table(unsigned feature=0){Bytes b(3904,0);put(b,0,1+ai.size(),4);put(b,4,1,4);put(b,8,generation.vehicle,8);put(b,32,local.physics,8);
        auto entry=[&](unsigned index,std::uint64_t ph,std::uint64_t ad,unsigned kind){auto off=64+index*64;
            put(b,off,ph,8);put(b,off+8,generation.vehicle,8);put(b,off+16,generation.vehicle,8);put(b,off+24,kind==1||on,4);
            put(b,off+28,kind==1&&feature?1:0,4);put(b,off+32,feature,4);put(b,off+36,kind,4);put(b,off+48,0x1ff,4);put(b,off+52,kind==1,4);put(b,off+56,ad,8);};
        entry(0,local.physics,local.adapter,1);for(unsigned i=0;i<ai.size();++i)entry(i+1,ai[i].physics,ai[i].adapter,2);return b;}
    bool prepare(){
        if(unknown){status="UNKNOWN: disconnect before any new explicit action";return false;}
        if(!binding()){status="Current offline player binding unavailable";return false;}
        if(installed)return true;
        generation={memory.processLifetime(),1,local.registration.timeSetRevision,local.registration.resetField,vehicle.generation(),local.registration.index+1};
        auto r=memory.visitInstall();status=r.message;installed=r.ok||r.uncertain;unknown=r.uncertain;return r.ok;
    }
public:
    std::string status="READY";
    explicit Session(vehicle::Session& v):vehicle(v),memory(v.visitMemory()){}
    bool active()const{return on;}
    bool busy()const{return !intent.empty();}
    bool faulted()const{return unknown;}
    bool toggleAi(){
        if(on){bool ok=disconnect();if(ok)status="Easy AI OFF / future damping stopped; pending action permission retired";return ok;}
        if(busy()){status="Another action is outstanding; Easy AI change refused";return false;}
        if(!prepare())return false;
        if(!on&&!opponents(memory,local,ai)){status="Offline positive AI classification unavailable; no publication";return false;}
        if(!binding()){status="Binding changed during AI classification";return false;}
        on=!on;published=table();auto r=memory.visitPublish(published);status=r.message;
        memory.recordAudit("visit_bindings_publish local=1 ai="+std::to_string(ai.size())+" epoch="+std::to_string(generation.vehicle)+" result="+std::to_string(r.ok)+" uncertain="+std::to_string(r.uncertain));
        if(!r.ok){on=false;unknown=r.uncertain;(void)memory.visitRemove();return false;}status=on?"Easy AI ON / offline positively classified opponents":"Easy AI OFF / future damping stopped";return true;
    }
    bool action(unsigned feature){
        if(busy()||unknown){status="BUSY/UNKNOWN: no backlog or retry";return false;}
        if(!prepare())return false;
        auto s=snapshot();auto id=coordinator.request(feature,generation);
        if(!coordinator.validate(id,s)){status="Action refused: current finite/queue/ownership guards";audit();return false;}
        s=snapshot();if(!coordinator.beginVisitAttempt(id,s)){status="Action changed before publication; refused";audit();return false;}
        // Publication is the sole command attempt. Native CAS claims at most one
        // gameplay operation; no host queue/momentum write exists on this route.
        published=table(feature);auto result=memory.visitPublish(published);
        memory.recordAudit("visit_command_publish intent="+id+" feature="+std::to_string(feature)+" result="+std::to_string(result.ok)+" uncertain="+std::to_string(result.uncertain));
        coordinator.finish(id,result.ok?actions::Writer::Match:actions::Writer::Unexpected,generation);
        intent=id;started=std::chrono::steady_clock::now();unknown=!result.ok;
        audit();status=result.ok?"PENDING: one native physics visit; no automatic replay":"UNKNOWN: command publication ambiguous; no retry";return result.ok;
    }
    void poll(bool force=false){
        if(!installed||unknown)return;auto now=std::chrono::steady_clock::now();if(!force&&now-last<std::chrono::milliseconds(100))return;last=now;
        if(!binding()){status="Session/driver changed: permissions retired";disconnect();return;}
        if(on){std::vector<Opponent> current;if(!opponents(memory,local,current)||current!=ai){status="AI registration changed: OFF; enable again after fresh acquisition";disconnect();return;}}
        if(intent.empty()&&!force&&now-lastTelemetry<std::chrono::seconds(1))return;
        Bytes observed;if(!memory.visitRead(observed)){unknown=true;status="UNKNOWN: native receipt unavailable; no retry";(void)memory.visitRemove();coordinator.disconnect();audit();return;}
        if(force||now-lastTelemetry>=std::chrono::seconds(1)){
            lastTelemetry=now;std::uint64_t aiApplied=0;
            for(std::size_t i=1;i<=ai.size();++i)aiApplied+=d(observed,64+i*64+40);
            memory.recordAudit("visit_observation visits="+std::to_string(q(observed,40))+" captured="+std::to_string(q(observed,16))+" authorized="+std::to_string(q(observed,32))+" ai_bindings="+std::to_string(ai.size())+" ai_applied="+std::to_string(aiApplied)+" command="+std::to_string(d(observed,92))+" player_applied="+std::to_string(d(observed,104)));
        }
        if(intent.empty())return;
        if(coordinator.observeVisit(intent,generation,d(observed,64+28),d(observed,64+40))){
            memory.recordAudit("visit_complete intent="+intent+" gameplay_pass=NOT_CLAIMED one_native_claim=1");intent.clear();status="READY / one native action completed; live acceptance required";audit();return;}
        if(now-started>std::chrono::seconds(5)){unknown=true;status="UNKNOWN: visit not confirmed within observation window; no replay";(void)memory.visitRemove();coordinator.disconnect();audit();}
    }
    bool disconnect(){
        on=false;coordinator.disconnect();audit();auto r=memory.visitRemove();
        if(!r.ok){unknown=true;status=r.message;return false;}
        installed=false;unknown=false;intent.clear();ai.clear();published.clear();return true;
    }
};
}
