#pragma once
#include "../RuntimeAudit.h"
#include <map>
namespace app {
// Logs normal OS transitions around the existing audit decorator. No option
// dispatch, scheduling, debug privilege or hidden auto-initialization occurs.
class Stage23Memory final:public ProcessMemory {
    std::unique_ptr<ProcessMemory> backend;
    std::function<void(const std::string&)> emit;
public:
    bool failed=false;
    std::map<historical::Address,unsigned> allocations;
    Stage23Memory(std::unique_ptr<ProcessMemory> m,std::function<void(const std::string&)> e):backend(std::move(m)),emit(std::move(e)){}
    bool mock()const override{return backend->mock();}
    void auditContext(const std::string& s)override{backend->auditContext(s);}
    void auditEvent(const std::string& s)override{backend->auditEvent(s);}
    historical::SystemInfo systemInfo()override{return backend->systemInfo();}
    std::vector<historical::Process> processes()override{return backend->processes();}
    bool responding(int p)override{return backend->responding(p);}
    historical::Address open(std::uint32_t a,bool b,int p)override{return backend->open(a,b,p);}
    bool alive(historical::Address h)override{return backend->alive(h);}
    bool wow64(historical::Address h,bool& b)override{return backend->wow64(h,b);}
    bool debugPrivilege(unsigned)override{throw std::runtime_error("Privilege changes forbidden in Stage 2/3 harness");}
    historical::Module module(int p)override{return backend->module(p);}
    bool query(historical::Address h,historical::Address a,historical::Region& r)override{return backend->query(h,a,r);}
    historical::Address allocate(historical::Address h,historical::Address a,std::uint32_t n,std::uint32_t t,std::uint32_t p)override{
        auto out=backend->allocate(h,a,n,t,p);unsigned err=out?0:backend->lastError();
        emit("\"event\":\"allocation\",\"requested\":"+std::to_string(a)+",\"address\":"+std::to_string(out)+",\"size\":"+std::to_string(n)+",\"type\":"+std::to_string(t)+",\"protection\":"+std::to_string(p)+",\"error\":"+std::to_string(err));
        if(out)allocations[out]=n;else{failed=true;throw std::runtime_error("Allocation failed; test stops before retry/fallback");}return out;
    }
    bool release(historical::Address h,historical::Address a,historical::Address n,std::uint32_t t)override{
        bool ok=backend->release(h,a,n,t);emit("\"event\":\"release\",\"address\":"+std::to_string(a)+",\"success\":"+(ok?"true":"false"));if(ok)allocations.erase(a);else failed=true;return ok;
    }
    bool protect(historical::Address h,historical::Address a,std::size_t n,std::uint32_t p,std::uint32_t& old)override{
        bool ok=backend->protect(h,a,n,p,old);unsigned err=ok?0:backend->lastError();if(!ok)failed=true;
        emit("\"event\":\"protection\",\"address\":"+std::to_string(a)+",\"size\":"+std::to_string(n)+",\"requested\":"+std::to_string(p)+",\"previous\":"+std::to_string(old)+",\"success\":"+(ok?"true":"false")+",\"error\":"+std::to_string(err));return ok;
    }
    bool read(historical::Address h,historical::Address a,std::uint8_t* b,std::size_t n,std::size_t& count)override{
        bool ok=backend->read(h,a,b,n,count);unsigned error=ok?0:backend->lastError();
        if(!ok||count!=n)emit("\"event\":\"read_failure\",\"address\":"+std::to_string(a)+",\"requested\":"+std::to_string(n)+",\"transferred\":"+std::to_string(count)+",\"api_success\":"+(ok?"true":"false")+",\"error\":"+std::to_string(error));
        return ok;
    }
    bool write(historical::Address h,historical::Address a,const historical::Bytes& b,std::size_t& count)override{
        bool ok=backend->write(h,a,b,count);if(!ok||count!=b.size())failed=true;return ok;
    }
    bool flush(historical::Address h,historical::Address a,std::size_t n)override{
        bool ok=backend->flush(h,a,n);if(!ok)failed=true;emit("\"event\":\"flush\",\"address\":"+std::to_string(a)+",\"success\":"+(ok?"true":"false"));return ok;
    }
    void close()override{backend->close();}
    unsigned lastError()const override{return backend->lastError();}
};
}
