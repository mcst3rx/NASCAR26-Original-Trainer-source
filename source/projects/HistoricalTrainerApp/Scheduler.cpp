#include "Scheduler.h"
#include <algorithm>
namespace app {
Scheduler::~Scheduler(){cancelAndJoin();}
void Scheduler::after(unsigned ms,historical::Done callback){timers.push({clock()+ms,++serial,generation,std::move(callback)});}
void Scheduler::submit(std::function<std::vector<historical::Address>()> work,historical::ScanDone complete,std::function<void(std::exception_ptr)> failed){
    workers.push_back({generation,std::async(std::launch::async,std::move(work)),std::move(complete),std::move(failed)});
}
void Scheduler::pump(){
    // Remove ready workers BEFORE callbacks: callbacks may submit more work,
    // cancel the generation, or initiate restoration.
    std::vector<Worker> ready;
    for(std::size_t i=0;i<workers.size();){
        if(workers[i].future.wait_for(std::chrono::milliseconds(0))==std::future_status::ready){ready.push_back(std::move(workers[i]));workers.erase(workers.begin()+static_cast<std::ptrdiff_t>(i));}
        else ++i;
    }
    for(auto& worker:ready){
        try {auto value=worker.future.get();if(worker.generation==generation)worker.complete(std::move(value));}
        catch(...){if(worker.generation==generation)worker.failed(std::current_exception());}
    }
    // Snapshot IDs prevents a zero-delay recurring job from starving messages.
    const auto limit=serial;
    while(!timers.empty() && timers.top().due<=clock() && timers.top().id<=limit){
        auto timer=timers.top();timers.pop();
        if(timer.generation==generation)timer.callback();
    }
}
void Scheduler::cancelAndJoin(){
    ++generation;while(!timers.empty())timers.pop();
    auto old=std::move(workers);workers.clear();
    for(auto& worker:old){try{worker.future.get();}catch(...){}}
}
}
