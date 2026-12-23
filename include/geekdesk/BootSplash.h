#pragma once
#include <cstdint>
#include "AlertState.h"
namespace geekdesk {
// What the board has already received since power-on.
struct BootProgress { bool wifi=false, time=false, alerts=false, weather=false; };
constexpr uint8_t bootStepCount=4;
inline uint8_t completedSteps(const BootProgress& p){return uint8_t(p.wifi)+uint8_t(p.time)+uint8_t(p.alerts)+uint8_t(p.weather);}
// Start-up screen: only the animated college mark while everything syncs (times count from
// power-on, the monotonic clock's zero). With a standing warning the splash still plays, but it
// yields no later than alertGraceMs, so an alert is never hidden for long; it also times out so a
// missing network can not keep it on screen.
class BootSplash {
public:
    static constexpr uint32_t minimumMs=1500, holdMs=500, alertGraceMs=8000, timeoutMs=25000;
    // True while the splash should be on screen.
    bool update(uint64_t now,const BootProgress& progress,const View& alert){
        if(finished_)return false;
        if(now>=timeoutMs||(alert.warning&&now>=alertGraceMs))return finish();
        if(completedSteps(progress)<bootStepCount){completeAt_=0;return true;}
        if(!completeAt_)completeAt_=now;
        if(now-completeAt_>=holdMs&&now>=minimumMs)return finish();
        return true;
    }
    // The minute of silence outranks the splash.
    void skip(){finished_=true;}
private:
    bool finish(){finished_=true;return false;}
    bool finished_=false;
    uint64_t completeAt_=0;
};
} // namespace geekdesk
