#pragma once
#include "ProcessMemory.h"
#include <filesystem>
#include <fstream>
#include <mutex>
#include <atomic>
namespace app {
std::string auditQuote(const std::string&);
// Observer/decorator only. The historical core never depends on this type.
class RuntimeAudit final:public ProcessMemory {
    std::unique_ptr<ProcessMemory> backend;
    std::ofstream log;
    std::mutex lock;
    std::string context="unclassified";
    std::uint64_t sequence=0;
    std::atomic<unsigned> writeError{0};
    std::atomic<bool> writeErrorValid{false};
    void record(const std::string&);
public:
    RuntimeAudit(std::unique_ptr<ProcessMemory>,const std::filesystem::path&);
    void auditContext(const std::string& value)override{context=value;}
    void auditEvent(const std::string& value)override{std::lock_guard<std::mutex> guard(lock);record("\"event\":\"application\",\"detail\":"+auditQuote(value));}
    bool mock()const override{return backend->mock();}
    historical::SystemInfo systemInfo()override{writeErrorValid=false;return backend->systemInfo();}
    std::vector<historical::Process> processes()override{writeErrorValid=false;return backend->processes();}
    bool responding(int p)override{writeErrorValid=false;return backend->responding(p);}
    historical::Address open(std::uint32_t a,bool b,int p)override{writeErrorValid=false;return backend->open(a,b,p);}
    bool alive(historical::Address h)override{writeErrorValid=false;return backend->alive(h);}
    bool wow64(historical::Address h,bool& b)override{writeErrorValid=false;return backend->wow64(h,b);}
    bool debugPrivilege(unsigned a)override{writeErrorValid=false;return backend->debugPrivilege(a);}
    historical::Module module(int p)override{writeErrorValid=false;return backend->module(p);}
    bool query(historical::Address h,historical::Address a,historical::Region& r)override{writeErrorValid=false;return backend->query(h,a,r);}
    historical::Address allocate(historical::Address h,historical::Address a,std::uint32_t n,std::uint32_t t,std::uint32_t p)override{writeErrorValid=false;return backend->allocate(h,a,n,t,p);}
    bool release(historical::Address h,historical::Address a,historical::Address n,std::uint32_t t)override{writeErrorValid=false;return backend->release(h,a,n,t);}
    bool protect(historical::Address h,historical::Address a,std::size_t n,std::uint32_t p,std::uint32_t& old)override{writeErrorValid=false;return backend->protect(h,a,n,p,old);}
    bool read(historical::Address h,historical::Address a,std::uint8_t* d,std::size_t n,std::size_t& c)override{writeErrorValid=false;return backend->read(h,a,d,n,c);}
    bool write(historical::Address,historical::Address,const historical::Bytes&,std::size_t&)override;
    bool flush(historical::Address h,historical::Address a,std::size_t n)override{writeErrorValid=false;return backend->flush(h,a,n);}
    void close()override{backend->close();}
    unsigned lastError()const override{return writeErrorValid.load()?writeError.load():backend->lastError();}
};
std::string auditTimestamp();
std::string auditHex(const historical::Bytes&);
std::string auditQuote(const std::string&);
}
