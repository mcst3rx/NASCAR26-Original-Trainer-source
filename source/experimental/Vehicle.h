#pragma once
#include "Career.h"
#include "DriverRegistration.h"
#include "ActionCoordinator.h"
#include "N26Catalog.h"
#include "GhostGuards.h"
#include <thread>
#include <sstream>
namespace vehicle {
using batch::Bytes;using career::q;using career::d;
inline float f(const Bytes& b,std::size_t o){float v=0;if(o+4<=b.size())std::memcpy(&v,b.data()+o,4);return v;}
inline Bytes scalar(float v){Bytes b(4);std::memcpy(b.data(),&v,4);return b;}
inline bool available(unsigned id){return (id>=5&&id<=11)||(id>=15&&id<=17)||id==20;}
inline bool pulse(unsigned id){return id>=15&&id<=17;}
struct Binding {std::uint64_t owner=0,adapter=0,physics=0;Bytes ownerId;std::array<Bytes,4> tireIds,tireSamples;driving::Registration registration;};
inline Bytes tireId(const Bytes& b){Bytes id;for(auto pair:{std::pair<std::size_t,std::size_t>{0x1e0,4},{0x228,24},{0x258,24},{0x418,8}})id.insert(id.end(),b.begin()+pair.first,b.begin()+pair.first+pair.second);return id;}
class Session {
    std::unique_ptr<batch::Memory> memory;std::atomic_bool cancel{false};std::future<bool> job;
    Binding binding;bool ready_=false,confirmed_=false,uncertain_=false;std::string workerStatus,comparisonDetail;std::uint64_t localGeneration_=0;
    // Desired settings belong to the user; enabled/owned bytes belong to one lifetime.
    bool tireRetryPending_=false;unsigned tireRetryCount_=0;
    std::array<bool,21> desired{},enabled{},failed{};std::array<double,21> values{};
    enum class Outcome { Ready, Retry, Ambiguous, Refused };
    Outcome outcome_=Outcome::Retry;
    bool captureWatching_=false;
    bool offlineTrusted_=false,watching_=false,automaticAsync_=true,hold_=false;
    std::uint64_t trustedProcess_=0;
    unsigned retrySeconds_=1;
    std::chrono::steady_clock::time_point retryAt_{};
    std::array<Bytes,4> retiredGripInstalled{};std::uint64_t retiredGripOwner_=0;
    bool demand()const{for(unsigned i=4;i<=11;++i)if(desired[i])return true;return desired[20];}
    void scheduleRetry(){retryAt_=std::chrono::steady_clock::now()+std::chrono::seconds(retrySeconds_);retrySeconds_=(std::min)(15u,retrySeconds_*2);}

    std::array<Bytes,4> gripOriginal,gripInstalled;std::array<bool,4> gripOwned{};
    actions::Coordinator actionCoordinator;std::chrono::steady_clock::time_point last{};
    static std::string rawHex(const Bytes& b){const char* digits="0123456789abcdef";std::string s;for(auto v:b){s+=digits[v>>4];s+=digits[v&15];}return s;}
    void retire(const char* reason){
        std::ostringstream s;s<<"retired generation="<<localGeneration_<<" owner="<<binding.owner<<" revision="<<binding.registration.timeSetRevision<<" reason="<<reason<<" rejection="<<comparisonDetail<<" stale_restoration=NOT_ATTEMPTED";
        for(unsigned i=0;i<4;++i)if(gripOwned[i])s<<" grip"<<i<<"_original="<<rawHex(gripOriginal[i])<<" installed="<<rawHex(gripInstalled[i]);
        actionCoordinator.disconnect();
        memory->recordAudit(s.str());comparisonDetail=s.str();
        retiredGripOwner_=0;for(unsigned i=0;i<4;++i){retiredGripInstalled[i]=gripOwned[i]?gripInstalled[i]:Bytes{};if(gripOwned[i])retiredGripOwner_=binding.owner;}
        enabled.fill(false);gripOwned.fill(false);gripOriginal={};gripInstalled={};actionCoordinator.disconnect();ready_=confirmed_=uncertain_=false;
        failed.fill(false);tireRetryPending_=false;tireRetryCount_=0;binding={};retryAt_={};retrySeconds_=1;
        status="Persistent settings ON / waiting for current session. Old ownership retired; guarded capture reacquisition pending.";
    }
    bool read(std::uint64_t a,Bytes& b,std::size_t n){return memory->inspect(a,b,n);}
    static std::uint64_t tire(const Binding& b,unsigned i){return b.owner+0x168+0x478*i;}
    bool structure(std::uint64_t owner,Binding& found,std::string* reason=nullptr){
        auto reject=[&](const char* why){if(reason)*reason=why;return false;};
        Bytes o,a,p;
        if(!read(owner,o,0x20)||q(o,0)!=memory->address(0x87c8450))return reject("owner_type");
        auto adapter=q(o,0x10);
        if(!read(adapter,a,0x28)||q(a,0)!=memory->address(0x880e848)||q(a,0x10)!=owner+0xa0)return reject("adapter_type_or_backlink");
        auto physics=q(a,0x20);
        if(!read(physics,p,0x120)||q(p,0)!=adapter)return reject("physics_backlink");
        for(std::size_t off:{0x8u,0xcu,0x10u,0x24u,0x28u,0x2cu,0x3cu,0x40u,0x44u})if(!std::isfinite(f(p,off)))return reject("physics_nonfinite");
        found.owner=owner;found.adapter=adapter;found.physics=physics;found.ownerId=o;
        for(unsigned i=0;i<4;++i){Bytes t;auto at=tire(found,i);
            if(!read(at,t,0x420)||d(t,0x1e0)!=i||d(t,0x260)!=i||q(t,0x238)!=0x70737553||q(t,0x230)!=at+0x418||q(t,0x268)!=owner)return reject("tire_identity");
            for(auto off:{0x358u,0x370u,0x388u})if(!std::isfinite(f(t,off))||f(t,off)<200||f(t,off)>800)return reject("tire_temperature_range");
            for(auto off:{0x394u,0x398u,0x39cu,0x40cu,0x410u})if(!std::isfinite(f(t,off))||f(t,off)<0||f(t,off)>1.001f)return reject("tire_wear_range");
            if(!std::isfinite(f(t,0x3b0))||f(t,0x3b0)<.1f||f(t,0x3b0)>10)return reject("grip_range");
            found.tireIds[i]=tireId(t);for(auto off:{0x358u,0x370u,0x388u,0x394u,0x398u,0x39cu,0x40cu})found.tireSamples[i].insert(found.tireSamples[i].end(),t.begin()+off,t.begin()+off+4);
        }return true;
    }
    bool guards(){
                const Bytes grip={0xf3,0x0f,0x10,0x87,0xb0,3,0,0,0xf3,0x0f,0x59,0x87,0xa0,3,0,0};
        const Bytes wear={0xf3,0x0f,0x5d,0x97,0x0c,4,0,0,0xf3,0x0f,0x11,0x97,0x0c,4,0,0};
        // Source reads only. These instructions are never patched by this backend.
        return driving::registrationSourcesMatch(*memory)&&memory->address(0x87c8450)&&memory->address(0x880e848)&&memory->sourceMatches(0x444f146,grip)&&memory->sourceMatches(0x444ee0f,wear);
    }
    bool valid(){
        Binding now;driving::Registration before,after;std::string why;
        auto reject=[&](const std::string& reason){comparisonDetail="binding_rejected owner="+std::to_string(binding.owner)+" reason="+reason;memory->recordAudit(comparisonDetail);return false;};
        if(!memory->alive())return reject("process_not_alive");
        if(memory->executionCaptureRequired()){std::uint64_t captured=0;if(!memory->playerCapture(captured)||captured!=binding.physics)return reject("execution_capture_changed");}
        if(!driving::readRegistration(*memory,binding.owner,before,&why))return reject(why);
        if(!before.primaryActive)return reject("primary_driver_not_active");
        if(!(before==binding.registration))return reject("registration_generation_changed revision_before="+std::to_string(binding.registration.timeSetRevision)+" revision_now="+std::to_string(before.timeSetRevision));
        if(!structure(binding.owner,now,&why))return reject(why);
        if(now.adapter!=binding.adapter||now.physics!=binding.physics)return reject("adapter_or_physics_changed");
        if(now.ownerId!=binding.ownerId)return reject("owner_header_changed before="+rawHex(binding.ownerId)+" after="+rawHex(now.ownerId));
        if(now.tireIds!=binding.tireIds)return reject("tire_identity_changed");
        if(!driving::readRegistration(*memory,binding.owner,after,&why))return reject(why);
        if(!(after==before))return reject("registration_changed_during_validation");
        return true;
    }
    bool resolve(bool observe){
        (void)observe; outcome_=Outcome::Retry; // The V7 structural resolver remains unchanged.
        if(!memory->connect(workerStatus)||!guards()){outcome_=Outcome::Refused;workerStatus="Vehicle build/source guard refused; settings paused";return false;}
        if(memory->executionCaptureRequired()){
            auto capture=memory->beginPlayerCapture();if(!capture.ok){outcome_=Outcome::Refused;workerStatus=capture.message;uncertain_=capture.uncertain;return false;}
        }
        std::vector<std::uint64_t> addresses;if(!memory->dataScan64(memory->address(0x87c8450),addresses,cancel,workerStatus))return false;
        std::vector<Binding> candidates;
        for(auto a:addresses){if(cancel)return false;Binding b;std::string why;
            const bool shape=structure(a,b,&why);const bool registered=shape&&driving::readRegistration(*memory,a,b.registration,&why);
            memory->recordAudit("candidate owner="+std::to_string(a)+" structure="+std::to_string(shape)+" registered="+std::to_string(registered)+" reason="+why);
            if(registered){const auto& r=b.registration;memory->recordAudit("candidate_registration owner="+std::to_string(a)+" physics="+std::to_string(b.physics)+" provider="+std::to_string(r.provider)+" context="+std::to_string(r.context)+" manager="+std::to_string(r.vehicleManager)+" primary_active="+std::to_string(r.primaryActive)+" driver="+std::to_string(r.driver)+" index="+std::to_string(r.index)+" revision="+std::to_string(r.timeSetRevision)+" reset="+std::to_string(r.resetField));}
            if(registered)candidates.push_back(b);
        }
        if(cancel)return false;
        const auto registeredCount=candidates.size();
        if(memory->executionCaptureRequired()){
            std::uint64_t captured=0;if(!memory->playerCapture(captured)||!captured){workerStatus="Waiting for a fresh game player-capture visit; no gameplay command queued";return false;}
            candidates.erase(std::remove_if(candidates.begin(),candidates.end(),[&](const Binding& b){return b.physics!=captured;}),candidates.end());
            memory->recordAudit("capture_selection registered="+std::to_string(registeredCount)+" authorized="+std::to_string(candidates.size())+" captured_physics="+std::to_string(captured));
        }
        memory->recordAudit("acquisition_candidates registered="+std::to_string(candidates.size())+" policy=unique_registered_player");
        if(candidates.size()!=1){outcome_=candidates.size()>1?Outcome::Ambiguous:Outcome::Retry;workerStatus=candidates.size()>1?"Ambiguous player registration: writes paused; fresh confirmation required once uniquely resolved.":"Persistent settings waiting for a registered driving session; no writes.";return false;}
        binding=candidates.front();
        if(!binding.registration.primaryActive){workerStatus="Persistent settings waiting for manual driver control; automatic reacquisition remains pending.";return false;}
        if(!valid()){workerStatus="Driving session changed during acquisition; no writes";return false;}
        ++localGeneration_;memory->recordAudit("acquired generation="+std::to_string(localGeneration_)+" owner="+std::to_string(binding.owner)+" provider="+std::to_string(binding.registration.provider)+" index="+std::to_string(binding.registration.index)+" revision="+std::to_string(binding.registration.timeSetRevision)+" offline_confirmation_required=1");
        outcome_=Outcome::Ready;workerStatus="Current driver/vehicle registered.";return true;
    }
    void acceptAcquisition(bool ok){
        ready_=ok;confirmed_=false;status=workerStatus;
        if(!ok){if(outcome_==Outcome::Ambiguous)offlineTrusted_=false;if(outcome_==Outcome::Refused)hold_=true;scheduleRetry();return;}
        retrySeconds_=1;hold_=false;
        if(offlineTrusted_&&trustedProcess_&&memory->processLifetime()==trustedProcess_){confirmed_=true;status="Current session validated; retained persistent settings will reapply with fresh baselines.";}
        else{offlineTrusted_=false;status="Current vehicle registered; confirm this offline player once before enabling controls.";}
    }
    void launchAcquisition(bool async){
        if(job.valid()||ready_)return;
        cancel=false;workerStatus.clear();status="Acquiring current driver / guarded execution capture; no action queued.";
        if(async)job=std::async(std::launch::async,[this]{return resolve(true);});
        else{try{acceptAcquisition(resolve(true));}catch(...){outcome_=Outcome::Refused;workerStatus="Acquisition exception: preferences retained; no writes";acceptAcquisition(false);}}
    }
    bool featureGuard(unsigned id){
        if(!valid()||!guards())return false;
        if(id==20){std::string why;if(!ghost::source(*memory)||!memory->verifyData(why)){status="Ghost current-build source/identity refused; no write";return false;}return true;}
        const auto target=batch::target(id);Bytes source;std::string why;
        if(!target||!memory->sourceMatches(target->guardRva,target->guard)){status="Vehicle feature source mismatch; no data write";return false;}
        if(!memory->verifyData(why)){status=why;return false;}return true;
    }
    bool installPersistent(unsigned id){
        if(!featureGuard(id))return false;
        if(id==11){
            for(unsigned i=0;i<4;++i){
                if(!read(tire(binding,i)+0x3b0,gripOriginal[i],4))return false;
                // A reset that retained our old modified coefficients has not supplied
                // a defensible fresh baseline. Never compound or restore the old baseline.
                if(binding.owner==retiredGripOwner_&&!retiredGripInstalled[i].empty()&&gripOriginal[i]==retiredGripInstalled[i]){status="Grip paused: new-session baseline still matches retired modified data; no compounding write.";return false;}
                gripInstalled[i]=scalar(f(gripOriginal[i],0)*static_cast<float>(values[id]/100.0));
            }
            for(unsigned i=0;i<4;++i){if(!valid()){retire("identity changed during Grip installation");return false;}auto r=memory->compareData(tire(binding,i)+0x3b0,gripOriginal[i],gripInstalled[i]);if(r.ok||r.uncertain)gripOwned[i]=true;if(!r.ok){status=r.message;restoreGrip();return false;}}
        }
        enabled[id]=true;if(!maintain(id)){enabled[id]=false;return false;}
        memory->recordAudit("persistent_applied feature="+std::to_string(id)+" generation="+std::to_string(localGeneration_)+" requested="+std::to_string(values[id]));return true;
    }
    void maintenanceFailed(unsigned id){
        if(!ready_)return;
        if(id==8&&tireRetryPending_&&++tireRetryCount_<=3){
            failed[id]=false;status="Tire ON / WAITING: concurrent wear update; reverify next maintenance tick ("+std::to_string(tireRetryCount_)+"/3)";
        }else{failed[id]=true;tireRetryPending_=false;}
        memory->recordAudit("maintenance_failed feature="+std::to_string(id)+" generation="+std::to_string(localGeneration_)+" retry="+std::to_string(id==8&&tireRetryPending_)+" reason="+status);
    }
    bool put(unsigned id,std::uint64_t a,const Bytes& value){
        if(!valid()){retire("identity changed before value write");return false;}
        Bytes before;if(!read(a,before,value.size())){status="Vehicle field unreadable";return false;}if(before==value)return true;
        if(id==8){
            auto detailed=memory->compareDataDetailed(a,before,value);status=detailed.result.message;
            // A tire scalar result is not a player ownership result. Revalidate
            // the entire graph after the operation; never mask a session change.
            if(!valid()){retire("identity changed during tire maintenance");return false;}
            if(detailed.result.ok)return true;
            const bool changed=detailed.outcome==batch::DataOutcome::CompareChanged||detailed.outcome==batch::DataOutcome::ReadbackChanged;
            if(changed&&detailed.observed.size()==4&&std::isfinite(f(detailed.observed,0))&&f(detailed.observed,0)>=0&&f(detailed.observed,0)<=1){
                tireRetryPending_=true;
            }
            // Unknown/failed/partial writes remain a latched Tire ERROR. They
            // cannot invalidate unrelated Fuel/Grip ownership if valid() passes.
            return false;
        }
        auto result=memory->compareData(a,before,value);status=result.message;uncertain_|=result.uncertain;return result.ok;
    }
    bool maintain(unsigned id){
        if(id==20){
            if(!featureGuard(id))return false;Bytes b;
            if(!read(binding.owner+0x2318,b,4)){status="Ghost current field unreadable";return false;}
            const auto before=d(b,0),after=ghost::enabledValue(before);
            if(before==after)return true;
            // Same bounded scalar backend as established vehicle maintenance.
            // A changed readback is an ERROR; no retry after an uncertain write.
            if(!valid())return false;
            Bytes desiredFlag(4);std::memcpy(desiredFlag.data(),&after,4);
            const auto result=memory->compareData(binding.owner+0x2318,b,desiredFlag);
            status=result.message;uncertain_|=result.uncertain;
            if(!valid()){retire("Ghost generation changed during maintenance");return false;}
            if(result.ok)memory->recordAudit("ghost_flag feature=20 original="+std::to_string(before)+" installed="+std::to_string(after)+" generation="+std::to_string(localGeneration_)+" gameplay=UNVERIFIED");
            return result.ok;
        }
        if(id==8){tireRetryPending_=false;if(!featureGuard(id))return false;}
        std::vector<std::pair<std::uint64_t,float>> fields;
        if(id==5)for(auto o:{0x1cecu,0x1cf0u,0x1cf4u,0x1cf8u})fields.push_back({binding.owner+o,0.0f});
        if(id==6){fields.push_back({binding.owner+0x1ce8,0.0f});fields.push_back({binding.owner+0x13c0,0.0f});}
        if(id==7)fields.push_back({binding.owner+0x1ce4,0.0f});
        if(id==9)for(auto o:{0x1354u,0x1424u})fields.push_back({binding.owner+o,292.0f});
        if(id==8)for(unsigned i=0;i<4;++i)for(auto o:{0x394u,0x398u,0x39cu,0x40cu,0x410u})fields.push_back({tire(binding,i)+o,1.0f});
        if(id==10)for(unsigned i=0;i<4;++i)for(auto o:{0x358u,0x370u,0x388u})fields.push_back({tire(binding,i)+o,static_cast<float>(values[id])/1.7916660308837890625f+254.0f});
        if(id==11){for(unsigned i=0;i<4;++i){Bytes b;if(!valid()||!read(tire(binding,i)+0x3b0,b,4)||b!=gripInstalled[i]){status="Grip input changed externally; stopped, restoration requires review";uncertain_=true;return false;}}return true;}
        for(const auto& field:fields)if(!put(id,field.first,scalar(field.second)))return false;
        if(id==8){if(tireRetryCount_){status="Tire ON / ACTIVE: complete current-generation maintenance verified";memory->recordAudit("tire_maintenance_recovered generation="+std::to_string(localGeneration_));}tireRetryCount_=0;tireRetryPending_=false;failed[8]=false;}
        return true;
    }
    bool restoreGrip(){
        bool ok=true;
        for(unsigned i=0;i<4;++i)if(gripOwned[i]){Bytes b;
            if(!valid()||!read(tire(binding,i)+0x3b0,b,4)){ok=false;continue;}
            if(b==gripOriginal[i]){gripOwned[i]=false;continue;}
            if(b!=gripInstalled[i]){ok=false;continue;}
            auto r=memory->compareData(tire(binding,i)+0x3b0,b,gripOriginal[i]);if(r.ok)gripOwned[i]=false;else ok=false;
        }
        if(!ok){uncertain_=true;status="GRIP RESTORE FAILURE: keep this session open; preserve log";}
        return ok;
    }
public:
    std::string status="Vehicle not bound";
    explicit Session(std::unique_ptr<batch::Memory> m):memory(std::move(m)){}
    ~Session(){disconnect();}
    bool staged()const{return false;}
    bool busy()const{return job.valid();}bool ready()const{return ready_;}bool confirmed()const{return confirmed_;}
    bool hasPreference()const{return demand();}
    bool requestPersistent(unsigned id,double value){
        if((id<5||id>11)&&id!=20)return false;
        if((id==10&&(!std::isfinite(value)||value<0||value>200))||(id==11&&(!std::isfinite(value)||value<25||value>300))){status="Editor value outside supported range; preference unchanged";return false;}
        if(desired[id])return false;
        desired[id]=true;values[id]=value;failed[id]=false;watching_=true;hold_=false;
        status="ON requested / waiting for validated current vehicle; no writes yet";
        memory->recordAudit("persistent_requested feature="+std::to_string(id)+" value="+std::to_string(value)+" applied=0");return true;
    }
    void cancelUnconfirmed(){if(!confirmed_){desired.fill(false);watching_=false;status="Offline confirmation declined; pending preferences cancelled; no writes";}}
    bool active(unsigned id)const{return ((id>=4&&id<=11)||id==20)&&desired[id];}
    bool applied(unsigned id)const{return id<enabled.size()&&enabled[id];}
    bool faulted(unsigned id)const{return id<failed.size()&&failed[id];}
    std::uint64_t generation()const{return localGeneration_;}
    double preferenceValue(unsigned id)const{return id<values.size()?values[id]:0;}
    void externalDemand(bool on){desired[4]=on;watching_|=on;}
    bool writeStateBlocked()const{return uncertain_;}
    std::string currentUnavailableReason()const{
        if(job.valid())return "vehicle acquisition running";
        if(!ready_)return "current vehicle/session not acquired";
        if(!confirmed_)return "initial offline confirmation pending";
        if(uncertain_)return "shared write state uncertain; ownership alone does not authorize writes";
        return "current session validation refused";
    }
    void recordStatus(const std::string& message){memory->recordAudit(message);}
    batch::Memory& visitMemory(){return *memory;}
    bool visitBinding(Binding& out){if(!current())return false;out=binding;return true;}
    bool current(){if(job.valid()||!ready_||!confirmed_||uncertain_)return false;if(!valid()){retire("current-session guard changed");return false;}return true;}
    bool finishObservation(){return false;} // Retained UI ABI; motion correlation is not ownership.
    std::string diagnostic()const{std::ostringstream s;s<<"owner=0x"<<std::hex<<binding.owner<<" adapter=0x"<<binding.adapter<<" physics=0x"<<binding.physics<<" provider=0x"<<binding.registration.provider<<" manager=0x"<<binding.registration.vehicleManager<<" generation="<<std::dec<<localGeneration_<<" revision="<<binding.registration.timeSetRevision<<'\n'<<comparisonDetail;return s.str();}
    void confirm(){if(ready_&&!job.valid()&&valid()){confirmed_=true;offlineTrusted_=true;trustedProcess_=memory->processLifetime();hold_=false;failed.fill(false);watching_=true;}else if(ready_)retire("changed before confirmation");}
    void begin(bool async=true,bool observe=true){
        (void)observe;automaticAsync_=async;watching_=true;captureWatching_=memory->executionCaptureRequired();hold_=false;
        if(job.valid())return;
        if(ready_&&valid())return;
        if(ready_)retire("explicit acquisition after transition");
        launchAcquisition(async);
    }
    std::string summary(){std::ostringstream s;s<<"OFFLINE driving-session confirmation\n\n";for(unsigned i=0;i<4;++i){Bytes b;if(!read(tire(binding,i)+0x40c,b,4))return "Record unreadable; do not confirm";s<<(i==0?"LF ":i==1?"RF ":i==2?"LR ":"RR ")<<static_cast<int>(std::ceil(f(b,0)*100))<<"%  ";}s<<"\n\nConfirm this is your current car in an OFFLINE driving session. Online local-player ownership is not validated in this build: choose No for Online.\n\nEnabled persistent settings will follow uniquely validated offline sessions automatically, using fresh baselines. Actions never replay. Disconnect before changing to Online.";return s.str();}
    bool action(unsigned id,double value){
        if(!available(id))return false;
        if(pulse(id)){
            actions::Generation g{memory->processLifetime(),25401836,binding.registration.timeSetRevision,binding.registration.resetField,localGeneration_,localGeneration_};
            auto intent=actionCoordinator.request(id,g);
            actionCoordinator.refuse(intent,n26catalog::reason(id));
            memory->recordAudit("action_intent="+intent+" feature="+std::to_string(id)+" state=REFUSED commit_attempted=0 no_retry=1 reason=solver_object_lifetime_unvalidated");
            status=n26catalog::reason(id);return false;
        }
        // OFF is processed before polling, including while an acquisition is in flight.
        if(!pulse(id)&&desired[id]){
            desired[id]=false;failed[id]=false;enabled[id]=false;if(id==8){tireRetryCount_=0;tireRetryPending_=false;}
            if(id==11&&!job.valid()&&ready_){if(!valid())retire("OFF after lifetime expired");else if(!restoreGrip())return false;}
            status=id==20?"Ghost OFF: no further flag maintenance. Native game owns flag clearing; no invented field restoration.":"OFF / preference cleared; it will not reapply in the next session";return true;
        }
        if(!ready_||!confirmed_||job.valid()||uncertain_||!valid()){if(ready_&&!job.valid()&&!valid())retire("action after transition");status="Current binding not ready; no action queued";return false;}
        if(!featureGuard(id))return false;
        if(id==10&&(!std::isfinite(value)||value<0||value>200)){status="Temperature range 0-200";return false;}
        if(id==11&&(!std::isfinite(value)||value<25||value>300)){status="Grip range 25-300% of captured baseline";return false;}
        values[id]=value;desired[id]=true;failed[id]=false;watching_=true;if(id==8){tireRetryCount_=0;tireRetryPending_=false;}
        if(!installPersistent(id)){maintenanceFailed(id);return false;}
        status="ON / persistent preference applied to current session";return true;
    }
    void poll(bool force=false){
        if(job.valid()){
            if(job.wait_for(std::chrono::seconds(0))==std::future_status::ready){try{acceptAcquisition(job.get());}catch(...){outcome_=Outcome::Refused;workerStatus="Acquisition exception: preferences retained; no writes";acceptAcquisition(false);}}
            return;
        }
        auto now=std::chrono::steady_clock::now();
        if(!force&&now-last<std::chrono::milliseconds(250))return;last=now;
        if(ready_&&!valid()){retire("session/reset/driver changed during polling");return;}
        if(!ready_){
            if(watching_&&(demand()||captureWatching_)&&!hold_&&(force||now>=retryAt_))launchAcquisition(automaticAsync_);
            return;
        }
        if(!confirmed_||uncertain_)return;

        for(unsigned id:{5u,6u,7u,8u,9u,10u,11u,20u}){
            if(!desired[id]||failed[id])continue;
            bool ok=enabled[id]?maintain(id):installPersistent(id);
            if(!ok){enabled[id]=false;maintenanceFailed(id);if(!ready_||uncertain_)break;}
        }
    }
    void quiesceAcquisition(){cancel=true;if(job.valid()){try{job.get();}catch(...){status="Acquisition cancelled";}}}
    bool disconnect(){
        // Explicit disconnect ends preferences and offline trust, unlike retirement.
        desired.fill(false);watching_=false;captureWatching_=false;offlineTrusted_=false;trustedProcess_=0;hold_=false;cancel=true;
        if(job.valid()){try{job.get();}catch(...){status="Acquisition cancelled after failure";}}
        if(memory->alive()&&ready_&&!valid())retire("expired before explicit disconnect");
        enabled.fill(false);
        if(memory->alive()){bool grip=restoreGrip();if(!grip)return false;}
        auto captureCleanup=memory->visitRemove();if(!captureCleanup.ok){uncertain_=true;status=captureCleanup.message;return false;}
        gripOwned.fill(false);actionCoordinator.disconnect();failed.fill(false);tireRetryPending_=false;tireRetryCount_=0;memory->close();ready_=confirmed_=uncertain_=false;retiredGripOwner_=0;retiredGripInstalled={};return true;
    }
};
}
