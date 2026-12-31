#pragma once
#include "../HistoricalTrainer/HistoricalTrainer.h"
#include <memory>
namespace app {
class ProcessMemory {
public:
    virtual ~ProcessMemory()=default;
    virtual void auditContext(const std::string&){} // Optional integration observer.
    virtual void auditEvent(const std::string&){}
    virtual bool mock()const=0;
    virtual historical::SystemInfo systemInfo()=0;
    virtual std::vector<historical::Process> processes()=0;
    virtual bool responding(int)=0;
    virtual historical::Address open(std::uint32_t,bool,int)=0;
    virtual bool alive(historical::Address)=0;
    virtual bool wow64(historical::Address,bool&)=0;
    virtual bool debugPrivilege(unsigned)=0;
    virtual historical::Module module(int)=0;
    virtual bool query(historical::Address,historical::Address,historical::Region&)=0;
    virtual historical::Address allocate(historical::Address,historical::Address,std::uint32_t,std::uint32_t,std::uint32_t)=0;
    virtual bool release(historical::Address,historical::Address,historical::Address,std::uint32_t)=0;
    virtual bool protect(historical::Address,historical::Address,std::size_t,std::uint32_t,std::uint32_t&)=0;
    virtual bool read(historical::Address,historical::Address,std::uint8_t*,std::size_t,std::size_t&)=0;
    virtual bool write(historical::Address,historical::Address,const historical::Bytes&,std::size_t&)=0;
    virtual bool flush(historical::Address,historical::Address,std::size_t)=0;
    virtual void close()=0;
    virtual unsigned lastError()const=0;
};
std::unique_ptr<ProcessMemory> makeWindowsProcessMemory();
unsigned windowsBackendInstances();
}
