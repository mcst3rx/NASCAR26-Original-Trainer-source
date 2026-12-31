#include "MockProcessMemory.h"
#include "../RuntimeAudit.h"
#include "../AppController.h"
#include <iostream>
using namespace app;using namespace historical;
static void check(bool x){if(!x)throw std::runtime_error("audit test assertion failed");}
int wmain(int argc,wchar_t** argv){
    if(argc!=2)return 2;auto folder=std::filesystem::path(argv[1]);unsigned passed=0;
    try{
        for(const auto& option:Options){
            auto mock=std::make_unique<MockProcessMemory>();auto* m=mock.get();
            RuntimeAudit audit(std::move(mock),folder/("audit-option-"+std::to_string(option.number)+".jsonl"));
            std::uint64_t now=0;Scheduler scheduler([&]{return now;});AppController c(audit,scheduler);c.initializeView();c.connect();
            for(const auto& hook:Hooks){c.engine().S[hook.slot]=m->sources[hook.slot];c.engine().T[hook.slot]=m->addAllocation(0x30000000+static_cast<Address>(hook.slot)*0x10000);}
            c.engine().T[12]=c.engine().T[13]=1;
            auto at=c.engine().T[option.slot]+option.flagOffset;c.dispatch(option.number);check(m->word(at)==option.firstCommand);
            if(option.toggle)c.dispatch(option.number);else{now=option.delayMs;c.pump();}
            check(m->word(at)==option.secondCommand);check(m->writes.size()==(option.number==19?4u:2u));++passed;
        }
        {
            auto mock=std::make_unique<MockProcessMemory>();auto* m=mock.get();auto at=m->addAllocation(0x30000000);
            m->open(0,false,42);RuntimeAudit audit(std::move(mock),folder/"audit-failures.jsonl");std::size_t count=0;
            m->failingReads.insert(at);check(!audit.write(MockProcessMemory::Handle,at,{1,2,3,4},count));check(m->writes.empty());++passed;
            m->failingReads.clear();m->failingWrites[at]=1;check(!audit.write(MockProcessMemory::Handle,at,{1,2,3,4},count));check(m->writes.size()==1);++passed;
        }
        {
            auto mock=std::make_unique<MockProcessMemory>();bool failed=false;
            try{RuntimeAudit audit(std::move(mock),folder/"missing-parent"/"audit.jsonl");}catch(const std::exception&){failed=true;}
            check(failed);++passed;
        }
        std::cout<<passed<<" audit tests passed\n";return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<" after "<<passed<<" passes\n";return 1;}
}
