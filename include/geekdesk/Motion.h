#pragma once
#include <cstdint>
namespace geekdesk {
// Restrained motion, computed from the monotonic clock only (no state, no allocation).
// Levels are 0..255 intensities; 255 is the static, full-strength colour.
namespace motion {
constexpr uint32_t colonPeriodMs=2000,barPeriodMs=2000,fadeInMs=200,bootFadeMs=600,bootPeriodMs=2400;
constexpr uint8_t colonFloor=112,barFloor=168,bootFloor=152;
// Smooth triangle wave 0..255 (smoothstep) over one period.
inline uint8_t wave(uint32_t ms,uint32_t period){
    const uint32_t t=(ms%period)*512/period;          // 0..511
    const uint32_t tri=t<256?t:511-t;                  // 0..255..0
    return uint8_t((tri*tri*(768-2*tri))>>16);         // smoothstep 0..255
}
// Eight-step quantisation: a colour that changes by less than a step is not worth repainting over SPI.
inline uint8_t quantised(uint32_t value){return value>=248?255:uint8_t(value/8*8);}
inline uint8_t level(uint32_t ms,uint32_t period,uint8_t floorLevel,bool enabled){
    if(!enabled)return 255;
    return quantised(floorLevel+uint32_t(255-floorLevel)*wave(ms,period)/255);
}
inline uint8_t colonLevel(uint32_t ms,bool enabled){return level(ms,colonPeriodMs,colonFloor,enabled);}
inline uint8_t barLevel(uint32_t ms,bool enabled){return level(ms,barPeriodMs,barFloor,enabled);}
// Start-up mark: fades in from black, then breathes slowly; static at full strength when reduced.
inline uint8_t bootLevel(uint32_t ms,bool enabled){
    if(!enabled)return 255;
    const uint8_t breathing=level(ms,bootPeriodMs,bootFloor,true);
    return ms>=bootFadeMs?breathing:uint8_t(uint32_t(breathing)*ms/bootFadeMs);
}
// Backlight ramp after a screen change: 0 at the change, `target` after fadeInMs.
// Reduce motion, and any alert screen, skip the ramp and use the target at once.
inline uint8_t fadeInBrightness(uint32_t sinceChangeMs,uint8_t target,bool enabled){
    if(!enabled||sinceChangeMs>=fadeInMs)return target;
    return uint8_t(uint32_t(target)*sinceChangeMs/fadeInMs);
}
} // namespace motion
} // namespace geekdesk
