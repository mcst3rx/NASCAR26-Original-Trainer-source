#pragma once
#include <functional>
namespace app {
// Presentation sink only. Existing core mute/write-success gates own emission.
class SoundFeedback {
    std::function<bool(bool)> output;
public:
    explicit SoundFeedback(std::function<bool(bool)> player):output(std::move(player)){}
    void confirmed(bool enabled) noexcept {try{if(output)(void)output(enabled);}catch(...){}}
};
// Native playback is asynchronous; the process owns the two persistent buffers.
bool playFeedbackTone(bool enabled) noexcept;
void stopFeedbackTone() noexcept;
}
