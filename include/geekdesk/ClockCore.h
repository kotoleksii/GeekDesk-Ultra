#pragma once
#include <cstdint>
namespace geekdesk {
// Poll more often than one complete uint32_t wrap (49.7 days).
class MonotonicClock {
public:
    uint64_t update(uint32_t raw) {
        if (started_) elapsed_ += static_cast<uint32_t>(raw - previous_);
        else started_ = true;
        previous_ = raw;
        return elapsed_;
    }
private:
    bool started_ = false;
    uint32_t previous_ = 0;
    uint64_t elapsed_ = 0;
};
struct ClockReading { bool valid; uint64_t utcSeconds; };
class ClockCore {
public:
    // Only an independently validated time sample may reach this function.
    bool synchronize(uint64_t utcSeconds, uint64_t monoMs) {
        if (utcSeconds < 1577836800ULL || utcSeconds >= 4102444800ULL ||
            (valid_ && monoMs < anchorMs_)) return false;
        anchorUtc_ = utcSeconds; anchorMs_ = monoMs; valid_ = true;
        return true;
    }
    ClockReading read(uint64_t monoMs) const {
        if (!valid_ || monoMs < anchorMs_) return {false, 0};
        const uint64_t utc = anchorUtc_ + (monoMs - anchorMs_) / 1000;
        return utc < 4102444800ULL ? ClockReading{true, utc} : ClockReading{false, 0};
    }
private:
    bool valid_ = false;
    uint64_t anchorUtc_ = 0, anchorMs_ = 0;
};
} // namespace geekdesk
