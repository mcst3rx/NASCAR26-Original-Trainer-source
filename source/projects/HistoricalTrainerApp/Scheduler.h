#pragma once
#include "../HistoricalTrainer/HistoricalTrainer.h"
#include <atomic>
#include <exception>
#include <future>
#include <queue>
namespace app {
// UI-thread-owned timer/completion queue; scan work runs off the UI thread.
// The same pump is driven by a virtual clock in tests and GetTickCount64 in UI.
class Scheduler {
    struct Timer { std::uint64_t due,id,generation; historical::Done callback; };
    struct Later { bool operator()(const Timer& a,const Timer& b)const{return a.due==b.due?a.id>b.id:a.due>b.due;} };
    struct Worker { std::uint64_t generation; std::future<std::vector<historical::Address>> future; historical::ScanDone complete; std::function<void(std::exception_ptr)> failed; };
    std::priority_queue<Timer,std::vector<Timer>,Later> timers;
    std::vector<Worker> workers;
    std::function<std::uint64_t()> clock;
    std::uint64_t serial=0,generation=1;
public:
    explicit Scheduler(std::function<std::uint64_t()> now):clock(std::move(now)){}
    ~Scheduler();
    void after(unsigned ms,historical::Done);
    void submit(std::function<std::vector<historical::Address>()>,historical::ScanDone,std::function<void(std::exception_ptr)>);
    void pump();
    void cancelAndJoin();
    std::size_t pendingTimers()const{return timers.size();}
    std::size_t pendingWorkers()const{return workers.size();}
};
}
