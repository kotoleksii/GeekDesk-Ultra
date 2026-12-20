#pragma once
#include <stdint.h>
namespace geekdesk {
// Counts observed link transitions, not SDK events missed between foreground ticks.
class WifiDiagnostics {
public:
    void observe(bool online, uint64_t now) {
        if (!initialized_) { initialized_ = true; online_ = online; since_ = now; return; }
        if (online == online_ || now < since_) return;
        online_ = online;
        since_ = now;
        if (!online && disconnects_ != UINT32_MAX) ++disconnects_;
    }
    uint32_t disconnects() const { return disconnects_; }
    uint64_t stateSeconds(uint64_t now) const {
        return initialized_ && now >= since_ ? (now - since_) / 1000 : 0;
    }
private:
    bool initialized_ = false, online_ = false;
    uint64_t since_ = 0;
    uint32_t disconnects_ = 0;
};
} // namespace geekdesk
