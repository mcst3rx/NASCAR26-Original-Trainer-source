#include "ErrorHandling.h"
#include <limits>
namespace app {
void ErrorHandling::report(ErrorCode code,const std::string& message,bool fatal) {
    std::lock_guard<std::mutex> lock(mutex);
    if (events.size()==1000) events.erase(events.begin());
    events.push_back({code,message,fatal});
}
std::vector<Event> ErrorHandling::snapshot() const { std::lock_guard<std::mutex> lock(mutex); return events; }
std::string ErrorHandling::latest() const { std::lock_guard<std::mutex> lock(mutex); return events.empty()?"":events.back().message; }
bool rel32Fits(std::uint64_t end,std::uint64_t target) {
    return target>=end ? target-end<=0x7fffffffULL : end-target<=0x80000000ULL;
}
const char* stateName(State s) {
    switch(s) {
    case State::Disconnected:return "Disconnected"; case State::Waiting:return "Waiting for game";
    case State::Ready:return "Connected (game effects unverified)"; case State::Initializing:return "Initializing";
    case State::Faulted:return "Error - review status"; case State::Stopping:return "Restoring";
    case State::Stopped:return "Disconnected / restored";
    } return "Unknown";
}
}
