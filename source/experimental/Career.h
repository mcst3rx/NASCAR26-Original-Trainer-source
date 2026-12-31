#pragma once
#include "Batch.h"
#include <future>
#include <set>
#include <array>
namespace career {
using batch::Bytes;
inline std::uint64_t q(const Bytes& b,std::size_t off){std::uint64_t v=0;if(off+8<=b.size())std::memcpy(&v,b.data()+off,8);return v;}
inline std::uint32_t d(const Bytes& b,std::size_t off){std::uint32_t v=0;if(off+4<=b.size())std::memcpy(&v,b.data()+off,4);return v;}
inline const Bytes RdGetter={0x48,0x8b,0x81,0xd8,0,0,0,0x49,0x89,0,0xc3};
inline const Bytes Getter={0x8b,0x41,0x28,0xc3,0x48,0x83,0xe9,0x18,0xe9,0xf3,0xff,0xff,0xff,0xcc,0xcc,0xcc};
struct Binding {std::uint64_t owner=0,money=0,rep=0;Bytes ownerId,moneyId,repId;std::uint64_t wpOwner=0,wp=0;Bytes wpOwnerId,wpId;std::uint64_t rd=0;Bytes rdId;};
inline bool available(unsigned id){return (id>=1&&id<=3)||id==19;}
class Session {
    std::unique_ptr<batch::Memory> memory;
    std::atomic_bool cancel{false};std::future<bool> job;Binding binding,rdBinding_;
    std::vector<Binding> workCandidates,rdCandidates;
    bool ready_=false;std::array<bool,20> enabled{};std::array<std::uint32_t,20> desired{};
    std::string workerStatus;std::chrono::steady_clock::time_point last{};
    bool read(std::uint64_t at,Bytes& b,std::size_t n){return memory->inspect(at,b,n);}
    static Bytes prefix(const Bytes& b){return Bytes(b.begin(),b.begin()+0x28);}
    bool structure(std::uint64_t object,Binding& out){
        Bytes m,o,r;
        if(!read(object,m,0x58)||q(m,0)!=memory->address(0x8a32a78)||q(m,0x40)!=memory->address(0x8a32d58)||q(m,0x48)!=memory->address(0x8a32d80))return false;
        auto owner=q(m,0x20);if(!read(owner,o,0x128)||q(o,0)!=memory->address(0x8a28168)||q(o,0x110)!=object)return false;
        auto rep=q(o,0x120);if(!read(rep,r,0x58)||q(r,0)!=memory->address(0x8a32a78)||q(r,0x20)!=owner||q(r,0x40)!=memory->address(0x8a32dc0)||q(r,0x48)!=memory->address(0x8a32d80))return false;
        // These flags were zero in the live-validated objects. Any change refuses instead of guessing lifecycle flags.
        if(d(m,8)||d(r,8)||d(o,8))return false;
        out.owner=owner;out.money=object;out.rep=rep;out.ownerId=prefix(o);out.moneyId=prefix(m);out.repId=prefix(r);return true;
    }
    bool wpStructure(std::uint64_t object,Binding& out){
        Bytes w,o;
        if(!read(object,w,0x58)||q(w,0)!=memory->address(0x8a32de8)||q(w,0x40)!=memory->address(0x8a330c8)||q(w,0x48)!=memory->address(0x8a330f0)||d(w,8))return false;
        auto owner=q(w,0x20);
        if(!read(owner,o,0xd8)||q(o,0)!=memory->address(0x8a2b638)||q(o,0x20)!=out.owner||q(o,0xc8)!=out.money||q(o,0xd0)!=object||d(o,8))return false;
        out.wpOwner=owner;out.wp=object;out.wpOwnerId=prefix(o);out.wpId=prefix(w);return true;
    }
    bool rdStructure(const Binding& candidate,Binding& out){
        // Same current-build wallet factory creates WP at D0 and RD at D8.
        // RD remains a distinct semantic route, never a WP fallback.
        Bytes owner,rd;Binding now=binding;
        if(!memory->address(0xf260001)||!memory->sourceMatches(0xf260001,RdGetter))return false;
        if(!wpStructure(candidate.wp,now)||now.wpOwner!=candidate.wpOwner||now.wpOwnerId!=candidate.wpOwnerId||now.wpId!=candidate.wpId)return false;
        if(!read(now.wpOwner,owner,0xe0))return false;const auto address=q(owner,0xd8);
        if(!address||address==now.wp||address==binding.money||address==binding.rep||!read(address,rd,0x58))return false;
        if(q(rd,0)!=memory->address(0x8a32de8)||q(rd,0x20)!=now.wpOwner||q(rd,0x40)!=memory->address(0x8a330c8)||q(rd,0x48)!=memory->address(0x8a330f0)||d(rd,8))return false;
        // Reference uses an eight-byte store. Current constructor initializes a
        // DWORD scalar. Preserve zero upper bytes; never clear unknown adjacent data.
        if(d(rd,0x54)!=0||d(rd,0x50)>999999999u)return false;
        out=now;out.rd=address;out.rdId=prefix(rd);return true;
    }
    bool resolve(){
        if(!memory->connect(workerStatus))return false;
        for(auto type:{0x8a32a78ull,0x8a32d58ull,0x8a32d80ull,0x8a28168ull,0x8a32dc0ull})if(!memory->address(type)){workerStatus="Career type resolver unavailable on current build; no writes";return false;}
        Bytes b;if(!memory->sourceMatches(0x4c0c010,Getter)){workerStatus="Career getter mismatch";return false;}
        std::vector<std::uint64_t> candidates;
        if(!memory->dataScan64(memory->address(0x8a32a78),candidates,cancel,workerStatus))return false;
        std::set<std::uint64_t> owners;Binding selected;
        for(auto object:candidates){if(cancel)return false;Binding candidate;if(structure(object,candidate)){owners.insert(candidate.owner);selected=std::move(candidate);}}
        if(owners.size()!=1){workerStatus="Career binding ambiguous/absent; leave Career home open and reconnect";return false;}
        std::vector<std::uint64_t> work;
        if(!memory->dataScan64(memory->address(0x8a32de8),work,cancel,workerStatus))return false;
        std::set<std::uint64_t> workOwners;Binding selectedWork=selected;
        for(auto object:work){if(cancel)return false;Binding candidate=selected;if(wpStructure(object,candidate)){workOwners.insert(candidate.wpOwner);workCandidates.push_back(candidate);selectedWork=std::move(candidate);}}
        binding=workOwners.size()==1?std::move(selectedWork):std::move(selected);
        rdCandidates.clear();for(const auto& c:workCandidates){Binding rd;if(rdStructure(c,rd))rdCandidates.push_back(rd);}
        // Visible-value correlation is deferred in lower-series saves. No first-candidate selection.
        workerStatus=binding.wp?"Career Money/WP/REP ready / data-only controls":"Money/REP ready. WP: enter CURRENT visible amount, press NUM1 to bind; then enter desired amount.";return true;
    }
    bool valid(unsigned id){
        if(!memory->alive())return false;Binding now;Bytes code;
        bool ok=memory->sourceMatches(0x4c0c010,Getter)&&structure(binding.money,now)&&now.owner==binding.owner&&now.rep==binding.rep&&now.ownerId==binding.ownerId&&now.moneyId==binding.moneyId&&now.repId==binding.repId;
        if(id==19){Binding rd;return ok&&rdBinding_.rd&&rdStructure(rdBinding_,rd)&&rd.rd==rdBinding_.rd&&rd.rdId==rdBinding_.rdId;}
        return ok&&(id!=2||(binding.wp&&wpStructure(binding.wp,now)&&now.wpOwner==binding.wpOwner&&now.wpOwnerId==binding.wpOwnerId&&now.wpId==binding.wpId));
    }
    bool write(unsigned id){
        if(!valid(id)){enabled.fill(false);ready_=false;status="Career identity changed; stopped. Reconnect in current Career.";return false;}
        const auto at=(id==1?binding.money:id==2?binding.wp:id==19?rdBinding_.rd:binding.rep)+0x50;Bytes b;
        if(!read(at,b,id==19?8:4)){enabled[id]=false;status="Career scalar unreadable; stopped";return false;}
        auto before=d(b,0);if(before==desired[id])return true;
        auto r=batch::Result{};
        if(id==19){
            if(d(b,4)!=0){enabled[id]=false;status="RD upper DWORD changed; no write";return false;}
            Bytes after(8,0);std::memcpy(after.data(),&desired[id],4);r=memory->compareData(at,b,after);
        }else r=memory->compareData32(at,before,desired[id]);status=r.message;
        if(!r.ok){enabled[id]=false;if(r.uncertain){enabled.fill(false);ready_=false;}}return r.ok;
    }
public:
    std::string status="Career not bound";
    explicit Session(std::unique_ptr<batch::Memory> m):memory(std::move(m)){}
    ~Session(){disconnect();}
    void begin(bool async=true){
        disconnect();cancel=false;workerStatus.clear();status="Binding Career resources read-only...";
        if(async)job=std::async(std::launch::async,[this]{return resolve();});
        else{ready_=resolve();status=workerStatus;}
    }
    bool ready()const{return ready_;}
    bool active(unsigned id)const{return id<enabled.size()&&enabled[id];}
    bool busy()const{return job.valid();}
    std::string candidateSummary(){
        if(job.valid())return "Binding in progress";
        std::string s;for(const auto& candidate:workCandidates){Bytes b;if(read(candidate.wp+0x50,b,4))s+="wp_object="+std::to_string(candidate.wp)+" owner="+std::to_string(candidate.wpOwner)+" value="+std::to_string(d(b,0))+"\n";}return s;
    }
    void poll(){
        if(job.valid()){
            if(job.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return;
            try{ready_=job.get();status=workerStatus;}catch(...){ready_=false;status="Career scan failed; no writes";}
        }
        if(!ready_)return;
        if(!memory->alive()){enabled.fill(false);ready_=false;status="NASCAR26 exited; Career binding invalidated";return;}
        auto now=std::chrono::steady_clock::now();if(now-last<std::chrono::milliseconds(250))return;last=now;
        for(unsigned id:{1u,2u,3u,19u})if(enabled[id])write(id);
    }
    bool action(unsigned id,std::uint32_t value){
        if(!available(id)){status="Invalid Career feature";return false;}
        if(enabled[id]){enabled[id]=false;status="Career edit OFF; edited balance retained, normal transactions resume";return true;}
        if(!ready_){status=job.valid()?"Career binding in progress; wait for READY":"Career not bound. Open Career home and reconnect.";return false;}
        if(id==19&&!rdBinding_.rd){
            if(!valid(1)){ready_=false;status="Career ownership changed; reconnect";return false;}
            std::vector<Binding> matches;
            for(const auto& candidate:rdCandidates){Binding now;Bytes b;
                if(rdStructure(candidate,now)&&read(now.rd+0x50,b,8)&&q(b,0)==value)matches.push_back(now);
            }
            if(matches.size()!=1){status="RD: enter CURRENT visible RD balance. Requires one distinct valid D8 wallet; no write.";return false;}
            // Keep independent WP selection unchanged when binding the RD route.
            const auto selected=matches.front();rdBinding_=selected;
            status="RD selected WITHOUT writing. Confirm displayed balance, then enter desired RD and press NUM3. Live correlation remains user verification.";return true;
        }
        if(id==2&&!binding.wp){
            if(!valid(1)){ready_=false;status="Career ownership changed; reconnect";return false;}
            std::vector<Binding> matches;
            for(const auto& c:workCandidates){Binding current=binding;Bytes b;
                if(wpStructure(c.wp,current)&&current.wpOwner==c.wpOwner&&current.wpId==c.wpId&&current.wpOwnerId==c.wpOwnerId&&read(c.wp+0x50,b,4)&&d(b,0)==value)matches.push_back(std::move(current));
            }
            if(matches.size()!=1){status="WP not uniquely matched. Enter CURRENT displayed WP and press NUM1; no write.";return false;}
            binding=std::move(matches[0]);status="WP bound WITHOUT writing. Enter desired WP and press NUM1 to enable.";return true;
        }
        if(value>999999999u){status="Career editor range: 0-999999999";return false;}
        if(!memory->verifyData(status)){ready_=false;enabled.fill(false);return false;}
        desired[id]=value;if(!write(id))return false;enabled[id]=true;last=std::chrono::steady_clock::now();status="Career edit active / refresh screen; OFF stops value maintenance";return true;
    }
    void disconnect(){
        enabled.fill(false);cancel=true;if(job.valid()){try{job.get();}catch(...){}}ready_=false;memory->close();binding={};rdBinding_={};workCandidates.clear();rdCandidates.clear();status="Career edits stopped; no gameplay code was changed";
    }
};
}
