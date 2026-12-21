#pragma once
#include <cstdint>

namespace geekdesk {
struct RequestTimingSnapshot {
    uint32_t getMs=0;
    uint32_t bodyMs=0;
    uint32_t closeMs=0;
    uint32_t totalMs=0;
    uint32_t sampledAtMs=0;
    bool valid=false;
};

struct RuntimeDiagnostics {
    uint32_t maxDrawGapMs=0;
    uint32_t maxAlertCycleMs=0;
    uint32_t maxWeatherCycleMs=0;
    uint32_t maxAdminCycleMs=0;
    RequestTimingSnapshot alerts;
    RequestTimingSnapshot weather;
};
} // namespace geekdesk
