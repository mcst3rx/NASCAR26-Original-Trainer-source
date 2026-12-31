#pragma once
#include "Batch.h"
#include "Diagnostics.h"
#include <functional>
#include <map>
#include <chrono>
namespace batch {
class Fleet {
    struct Entry {std::unique_ptr<Memory> memory;std::unique_ptr<Session> session;std::chrono::steady_clock::time_point started;bool finished=false;};
    std::map<unsigned,Entry> entries;std::function<std::unique_ptr<Memory>()> factory;bool live=false;
    static unsigned group(unsigned id){return id==6||id==7||id==9?5:id==13?12:id>=14&&id<=17?14:id;}
public:
    std::string status;
    explicit Fleet(std::function<std::unique_ptr<Memory>()> f):factory(std::move(f)){}
    bool connect(){live=true;return true;}bool connected()const{return live;}
    bool dirty()const{for(const auto& p:entries)if(p.second.session->dirty())return true;return false;}
    bool active(unsigned id)const{auto p=entries.find(group(id));return p!=entries.end()&&p->second.session->id()==id&&p->second.session->enabled()&&!target(id)->pulse&&!diagnostic(id);}
    bool owns(unsigned id)const{auto p=entries.find(group(id));return p!=entries.end()&&p->second.session->id()==id&&p->second.session->dirty();}
    Result cleanupResult(unsigned id)const{auto p=entries.find(group(id));return p==entries.end()?Result{}:p->second.session->cleanupResult();}
    bool restore(unsigned id){auto p=entries.find(group(id));if(p==entries.end()||p->second.session->id()!=id)return true;bool ok=p->second.session->disable();status=p->second.session->status;return ok;}
    bool pending(unsigned id){auto p=entries.find(group(id));return p!=entries.end()&&p->second.session->id()==id&&p->second.session->dirty()&&p->second.memory->pending();}
    void poll(){for(auto& p:entries){auto& e=p.second;e.session->poll();unsigned id=e.session->id();if(e.session->dirty()&&target(id)->pulse&&!diagnostic(id)&&!e.finished){if(!e.memory->pending()){e.finished=true;status="READY / action command consumed. Neutral source retained for reuse; Disconnect restores.";}else if(std::chrono::steady_clock::now()-e.started>=std::chrono::seconds(30)){e.finished=true;bool ok=e.session->disable();status=ok?"Action timed out without consumption; source restored. No automatic retry.":e.session->status;}}
    if(e.session->dirty()&&diagnostic(id)&&!e.finished){
        if(!e.memory->pending()||std::chrono::steady_clock::now()-e.started>=std::chrono::seconds(10)){e.finished=true;bool ok=e.session->disable();status=ok?"Diagnostic finished / sources restored. Receiver records are not gameplay PASS.":e.session->status;}
    }}}
    bool action(unsigned id,double value){
        if(!live||!target(id)){status="Connect first / RESEARCH";return false;}
        auto key=group(id);auto it=entries.find(key);
        if(it==entries.end()){Entry e;e.memory=factory();e.session=std::make_unique<Session>(*e.memory);if(!e.session->connect()){status=e.session->status;return false;}it=entries.emplace(key,std::move(e)).first;}
        auto& e=it->second;
        if(e.session->dirty()&&e.session->id()!=id){if(e.memory->pending()){status="This action shares an armed source. Wait for completion or Disconnect to cancel.";return false;}if(!e.session->disable()){status=e.session->status;return false;}}
        bool ok=e.session->action(id,value);status=e.session->status;if(ok){e.started=std::chrono::steady_clock::now();e.finished=false;}return ok;
    }
    bool disable(){bool ok=true;for(auto& p:entries){if(!p.second.session->disable()){status=p.second.session->status;ok=false;}}return ok;}
    bool disconnect(){bool ok=true;for(auto& p:entries){if(!p.second.session->disconnect()){status=p.second.session->status;ok=false;}}if(ok){entries.clear();live=false;}return ok;}
};
}
