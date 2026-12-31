#pragma once
#include "../ProcessMemory.h"
#include <map>
#include <set>
#include <mutex>
#include <atomic>
namespace app {
class MockProcessMemory final:public ProcessMemory {
public:
    struct Write { historical::Address address;historical::Bytes bytes;bool succeeded;std::size_t transferred; };
    struct Block { historical::Bytes bytes;std::uint32_t protect,type;bool allocation; };
    mutable std::recursive_mutex mutex;
    std::map<historical::Address,Block> blocks;
    std::vector<Write> writes;
    std::vector<historical::Address> releases;
    std::map<int,historical::Address> sources;
    std::map<historical::Address,int> failingWrites;
    std::set<historical::Address> failingReads,failingProtect,failingRelease;
    bool present=true,opened=false,exited=false,failOpen=false,failAllocation=false,missingModule=false;
    int pid=42;
    unsigned allocationsAttempted=0,closes=0,privileges=0;
    unsigned scanDelayMs=0;
    std::atomic<bool> scanReadEntered{false};
    historical::Address forcedAllocation=0;
    static constexpr historical::Address Base=0x10000000,Handle=0x1234;
    MockProcessMemory();
    bool mock()const override{return true;}
    void seed(historical::Address,const historical::Bytes&);
    historical::Bytes inspect(historical::Address,std::size_t)const;
    std::uint32_t word(historical::Address)const;
    historical::Address addAllocation(historical::Address,unsigned size=0x1000);
    void duplicatePattern(int slot);
    historical::SystemInfo systemInfo()override;
    std::vector<historical::Process> processes()override;
    bool responding(int)override{return true;}
    historical::Address open(std::uint32_t,bool,int)override;
    bool alive(historical::Address)override;
    bool wow64(historical::Address,bool& x)override{x=false;return true;}
    bool debugPrivilege(unsigned)override{++privileges;return true;}
    historical::Module module(int)override;
    bool query(historical::Address,historical::Address,historical::Region&)override;
    historical::Address allocate(historical::Address,historical::Address,std::uint32_t,std::uint32_t,std::uint32_t)override;
    bool release(historical::Address,historical::Address,historical::Address,std::uint32_t)override;
    bool protect(historical::Address,historical::Address,std::size_t,std::uint32_t,std::uint32_t&)override;
    bool read(historical::Address,historical::Address,std::uint8_t*,std::size_t,std::size_t&)override;
    bool write(historical::Address,historical::Address,const historical::Bytes&,std::size_t&)override;
    bool flush(historical::Address,historical::Address,std::size_t)override{return true;}
    void close()override{std::lock_guard<std::recursive_mutex> lock(mutex);opened=false;++closes;}
    unsigned lastError()const override{return 5;}
};
}
