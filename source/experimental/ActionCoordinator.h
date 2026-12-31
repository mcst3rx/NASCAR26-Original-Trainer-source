#pragma once
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <mutex>
#include <optional>
#include <string>
#include <vector>
namespace actions {
enum class State {READY,REQUESTED,VALIDATING,COMMIT_ATTEMPTED,PENDING_OBSERVATION,COMPLETE,REFUSED,UNKNOWN};
enum class Writer {NotCalled,ValidationRefused,AccessDenied,CompareChanged,Match,ConsumedBeforeReadback,Failed,Partial,Unreadable,Unexpected,OwnershipLost,GenerationChanged};
struct Generation {
    std::uint64_t processCreation=0,module=0,revision=0,reset=0,vehicle=0,provider=0;
    bool operator==(const Generation& o)const{return processCreation==o.processCreation&&module==o.module&&revision==o.revision&&reset==o.reset&&vehicle==o.vehicle&&provider==o.provider;}
};
using Vector=std::array<float,3>;
struct Snapshot {
    Generation generation;Vector base{},main{},secondary{};float inverseMass=0;
    bool owned=false,primary=false,sourceValid=false,unique=false,wheels=false;
};
struct Transition {State state;std::int64_t timestamp;};
struct Receipt {
    std::string intent;unsigned feature=0;Generation generation;bool attempted=false;
    Writer writer=Writer::NotCalled;State state=State::READY;std::string observation="NOT_OBSERVED",reason;
    std::vector<Transition> history;
}; // Deliberately contains no heap address, handle, binding or callback.
inline bool bounded(float f){return std::isfinite(f)&&std::abs(f)<=1000000.0f;}
inline std::optional<Vector> calculate(unsigned feature,const Snapshot& s){
    if(!s.owned||!s.primary||!s.sourceValid||!s.unique||!s.wheels||!s.generation.processCreation||!s.generation.module||!s.generation.vehicle||!s.generation.provider)return {};
    if(!(s.inverseMass>0&&s.inverseMass<=1&&std::isfinite(s.inverseMass)))return {};
    Vector result{};
    for(unsigned i=0;i<3;++i){
        if(!bounded(s.base[i])||s.main[i]!=0||s.secondary[i]!=0||std::signbit(s.main[i])||std::signbit(s.secondary[i])||!std::isfinite(s.main[i])||!std::isfinite(s.secondary[i]))return {};
        result[i]=feature==15?s.base[i]:feature==16?-s.base[i]:feature==17?(i==2?10000.0f:0.0f):0.0f;
        if(!bounded(s.base[i]+result[i])||std::abs(result[i]*s.inverseMass)>100.0f)return {};
    }
    if(feature<15||feature>17||result==Vector{})return {};
    return result;
}
// This mutex serializes HOST intent state only. It cannot lock the game solver,
// prevent heap retirement, or make a multi-component WPM operation atomic.
class Coordinator {
    mutable std::mutex mutex;std::vector<Receipt> receipts;std::optional<std::size_t> current;Snapshot validated;
    inline static std::atomic<std::uint64_t> sequence{0};
    static std::int64_t now(){return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::system_clock::now().time_since_epoch()).count();}
    void state(Receipt& r,State s,const std::string& why={}){r.state=s;r.reason=why;r.history.push_back({s,now()});}
    Receipt* find(const std::string& id){return current&&receipts[*current].intent==id?&receipts[*current]:nullptr;}
public:
    std::string request(unsigned feature,const Generation& generation,bool deliberate=true){
        std::lock_guard<std::mutex> lock(mutex);
        Receipt r;r.intent=std::to_string(now())+"-"+std::to_string(++sequence);r.feature=feature;r.generation=generation;state(r,State::READY);
        auto id=r.intent;
        bool busy=current&&receipts[*current].state!=State::COMPLETE&&receipts[*current].state!=State::REFUSED;
        if(!deliberate||feature<15||feature>17||busy){state(r,State::REFUSED,busy?"BUSY_OR_UNKNOWN":"NOT_A_DELIBERATE_ACTION");receipts.push_back(r);return id;}
        state(r,State::REQUESTED);receipts.push_back(r);current=receipts.size()-1;return id;
    }
    bool validate(const std::string& id,const Snapshot& s){
        std::lock_guard<std::mutex> lock(mutex);auto* r=find(id);if(!r||r->state!=State::REQUESTED)return false;
        state(*r,State::VALIDATING);
        if(!(r->generation==s.generation)||!calculate(r->feature,s)){r->writer=Writer::ValidationRefused;state(*r,State::REFUSED,"VALIDATION_OR_GENERATION");return false;}validated=s;return true;
    }
    bool refuse(const std::string& id,const std::string& why,Writer outcome=Writer::ValidationRefused){
        std::lock_guard<std::mutex> lock(mutex);auto* r=find(id);if(!r||r->attempted||!(r->state==State::REQUESTED||r->state==State::VALIDATING))return false;
        r->writer=outcome;state(*r,State::REFUSED,why);return true;
    }
    // Future backend must call this immediately BEFORE its sole mutation attempt.
    // Candidate production code does not call it: lifetime gate remains closed.
    bool beginAttempt(const std::string& id,const Snapshot& fresh){
        std::lock_guard<std::mutex> lock(mutex);auto* r=find(id);if(!r||r->state!=State::VALIDATING||r->attempted)return false;
        if(!(fresh.generation==r->generation)||fresh.base!=validated.base||fresh.inverseMass!=validated.inverseMass||!calculate(r->feature,fresh)){state(*r,State::REFUSED,"STATE_CHANGED_BEFORE_COMMIT");return false;}
        r->attempted=true;state(*r,State::COMMIT_ATTEMPTED);return true;
    }
    bool finish(const std::string& id,Writer result,const Generation& fresh){
        std::lock_guard<std::mutex> lock(mutex);auto* r=find(id);if(!r||!r->attempted||r->state!=State::COMMIT_ATTEMPTED)return false;
        r->writer=result;
        if(!(fresh==r->generation)||result!=Writer::Match){state(*r,State::UNKNOWN,"POST_ATTEMPT_AMBIGUITY_NO_RETRY");return false;}
        state(*r,State::PENDING_OBSERVATION);return true;
    }
    bool observe(const std::string& id,const Generation& fresh,bool ownership,bool empty){
        std::lock_guard<std::mutex> lock(mutex);auto* r=find(id);if(!r||r->state!=State::PENDING_OBSERVATION)return false;
        if(!ownership||!(fresh==r->generation)){state(*r,State::UNKNOWN,"OBSERVATION_IDENTITY_LOST");return false;}
        if(empty){r->observation="QUEUE_EMPTY_NOT_GAMEPLAY_PASS";state(*r,State::COMPLETE);return true;}return false;
    }
    bool beginVisitAttempt(const std::string& id,const Snapshot& fresh){
        std::lock_guard<std::mutex> lock(mutex);auto* r=find(id);
        if(!r||r->state!=State::VALIDATING||r->attempted)return false;
        if(!(fresh.generation==r->generation)||!calculate(r->feature,fresh)){state(*r,State::REFUSED,"VISIT_PUBLICATION_VALIDATION");return false;}
        r->attempted=true;state(*r,State::COMMIT_ATTEMPTED);return true;
    }
    bool observeVisit(const std::string& id,const Generation& generation,unsigned command,unsigned hits){
        std::lock_guard<std::mutex> lock(mutex);auto* r=find(id);
        if(!r||r->state!=State::PENDING_OBSERVATION)return false;
        if(!(generation==r->generation)||command>3||hits>1){state(*r,State::UNKNOWN,"VISIT_RECEIPT_AMBIGUOUS_NO_RETRY");return false;}
        if(command==3&&hits==1){r->observation="NATIVE_VISIT_COMPLETE_NOT_GAMEPLAY_PASS";state(*r,State::COMPLETE);return true;}
        return false;
    }
    void disconnect(){
        std::lock_guard<std::mutex> lock(mutex);if(!current)return;auto& r=receipts[*current];
        if(r.state!=State::COMPLETE&&r.state!=State::REFUSED)state(r,r.attempted?State::UNKNOWN:State::REFUSED,"PERMISSION_RETIRED_NO_COMPENSATING_WRITE");
        current.reset(); // A new explicit intent may start; the old receipt cannot replay.
    }
    std::vector<Receipt> history()const{std::lock_guard<std::mutex> lock(mutex);return receipts;}
};
}
