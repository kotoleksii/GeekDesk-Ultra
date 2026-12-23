#pragma once
#include <cstdint>
#include "AlertState.h"
namespace geekdesk {
// What the board has already received since power-on.
struct BootProgress { bool wifi=false, time=false, alerts=false, weather=false; };
constexpr uint8_t bootStepCount=4;
inline uint8_t completedSteps(const BootProgress& p){return uint8_t(p.wifi)+uint8_t(p.time)+uint8_t(p.alerts)+uint8_t(p.weather);}
// Start-up card (times count from power-on, the monotonic clock's zero) with the college identity. It never hides an alert: any warning, restored or fresh,
// ends or skips the splash, and the whole thing times out so a missing
// network can not keep it on screen.
class BootSplash {
public:
    static constexpr uint32_t minimumMs=1500, holdMs=500, timeoutMs=25000, lineWidth=120, stepMs=300;
    // True while the splash should be on screen.
    bool update(uint64_t now,const BootProgress& progress,const View& alert){
        if(finished_)return false;
        if(alert.warning)return finish();
        if(!started_){started_=true;lastLineAt_=now;}
        steps_=completedSteps(progress);
        if(now>=timeoutMs)return finish();
        if(steps_<bootStepCount)completeAt_=0;
        else{if(!completeAt_)completeAt_=now;if(now-completeAt_>=holdMs&&now>=minimumMs)return finish();}
        return true;
    }
    // The minute of silence outranks the splash.
    void skip(){finished_=true;}
    uint8_t steps()const{return steps_;}
    // Width in pixels of the filled progress line. Smooth growth (about stepMs per step) unless motion is reduced.
    uint8_t linePixels(uint64_t now,bool smooth){
        const uint32_t target=lineWidth*steps_/bootStepCount;
        if(!smooth){shown_=target;lastLineAt_=now;return uint8_t(shown_);}
        const uint32_t room=uint32_t(now-lastLineAt_)*(lineWidth/bootStepCount)/stepMs;
        if(room){shown_=shown_<target?(target-shown_<=room?target:shown_+room):target;lastLineAt_=now;}
        return uint8_t(shown_);
    }
private:
    bool finish(){finished_=true;return false;}
    bool started_=false,finished_=false;
    uint64_t completeAt_=0,lastLineAt_=0;
    uint8_t steps_=0;uint32_t shown_=0;
};
} // namespace geekdesk
