#pragma once
#include "ReadOnlyBinding.h"
#include <atomic>
#include <mutex>
#include <thread>
namespace ro {
struct Status {bool running=false,verified=false;unsigned pid=0;std::string detail="Not Connected";};
class Session {std::atomic<bool> cancel{false};mutable std::mutex mutex;Status status;std::thread worker;void run();void publish(bool,const std::string&,unsigned=0);public:~Session(){stop();}void start();void stop();Status snapshot()const{std::lock_guard<std::mutex> l(mutex);return status;}};
std::string diagnosticPath();
}
