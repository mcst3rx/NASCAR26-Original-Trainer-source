#include "SoundFeedback.h"
#include <windows.h>
#include <mmsystem.h>
#include <vector>
#include <cmath>
#include <cstdint>
namespace app {
static std::vector<std::uint8_t> tone(double frequency){
    constexpr unsigned rate=24000,count=2160; // 90 ms, mono PCM16.
    std::vector<std::uint8_t> b(44+count*2,0);
    auto word=[&](unsigned at,std::uint32_t value,unsigned n){for(unsigned i=0;i<n;++i)b[at+i]=static_cast<std::uint8_t>(value>>(8*i));};
    auto tag=[&](unsigned at,const char* s){for(unsigned i=0;i<4;++i)b[at+i]=static_cast<std::uint8_t>(s[i]);};
    tag(0,"RIFF");word(4,36+count*2,4);tag(8,"WAVE");tag(12,"fmt ");word(16,16,4);word(20,1,2);word(22,1,2);
    word(24,rate,4);word(28,rate*2,4);word(32,2,2);word(34,16,2);tag(36,"data");word(40,count*2,4);
    for(unsigned i=0;i<count;++i){double t=static_cast<double>(i)/rate;double envelope=std::sin(3.141592653589793*i/(count-1));
        auto sample=static_cast<std::int16_t>(4400.0*envelope*envelope*std::sin(6.283185307179586*frequency*t));
        word(44+i*2,static_cast<std::uint16_t>(sample),2);}
    return b;
}
bool playFeedbackTone(bool enabled) noexcept {
    try{
        static const auto high=tone(1040.0),low=tone(620.0);
        const auto& wave=enabled?high:low;
        return PlaySoundW(reinterpret_cast<LPCWSTR>(wave.data()),nullptr,SND_MEMORY|SND_ASYNC|SND_NODEFAULT)!=FALSE;
    }catch(...){return false;}
}
void stopFeedbackTone() noexcept {(void)PlaySoundW(nullptr,nullptr,0);}
}
