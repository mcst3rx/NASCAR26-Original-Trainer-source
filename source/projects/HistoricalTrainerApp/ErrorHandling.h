#pragma once
#include <cstdint>
#include <mutex>
#include <stdexcept>
#include <string>
#include <vector>
namespace app {
enum class Behavior { Historical, SafeIntegration };
enum class State { Disconnected, Waiting, Ready, Initializing, Faulted, Stopping, Stopped };
enum class ErrorCode {
    ProcessNotFound, ProcessExited, ModuleNotFound, AobNotFound, MultipleMatches,
    AllocationFailed, Rel32Range, ProtectionFailed, ReadFailed, WriteFailed,
    PartialInstall, PartialRestore, InvalidNumber, StalePointer, Busy,
    RepeatedShutdown, GameRestart, OpenFailed, OriginalBytesMismatch,
    ScanSize, Cancelled, HotkeyConflict, Internal
};
struct Event { ErrorCode code; std::string message; bool fatal; };
class Failure : public std::runtime_error {
public:
    ErrorCode code;
    Failure(ErrorCode c,const std::string& text):std::runtime_error(text),code(c){}
};
class ErrorHandling {
    mutable std::mutex mutex;
    std::vector<Event> events;
public:
    void report(ErrorCode,const std::string&,bool fatal=false);
    std::vector<Event> snapshot() const;
    std::string latest() const;
};
bool rel32Fits(std::uint64_t instructionEnd,std::uint64_t target);
const char* stateName(State);
}
