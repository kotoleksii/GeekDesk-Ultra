#pragma once
#include <cstdint>
namespace geekdesk {
// What the board has already received since power-on.
struct BootProgress { bool wifi=false, time=false, alerts=false, weather=false; };
constexpr uint8_t bootStepCount=4;
inline uint8_t completedSteps(const BootProgress& p){return uint8_t(p.wifi)+uint8_t(p.time)+uint8_t(p.alerts)+uint8_t(p.weather);}
// Start-up screen: only the animated college mark while everything syncs (times count from
// power-on, the monotonic clock's zero). The owner chose that it does not yield to an alert (the
// region's warning is often standing): Home carries the alert capsule right after it, and the full
// alert screen follows the usual schedule. It times out so a missing network can not keep it on screen.
class BootSplash {
public:
    static constexpr uint32_t minimumMs=1500, holdMs=500, timeoutMs=25000;
    // True while the splash should be on screen.
    bool update(uint64_t now,const BootProgress& progress){
        if(finished_)return false;
        if(now>=timeoutMs)return finish();
        if(completedSteps(progress)<bootStepCount){completeAt_=0;return true;}
        if(!completeAt_)completeAt_=now;
        if(now-completeAt_>=holdMs&&now>=minimumMs)return finish();
        return true;
    }
    // Still true on the frame that ends the splash, until update() is called.
    bool active()const{return !finished_;}
    // The minute of silence outranks the splash.
    void skip(){finished_=true;}
private:
    bool finish(){finished_=true;return false;}
    bool finished_=false;
    uint64_t completeAt_=0;
};
} // namespace geekdesk
