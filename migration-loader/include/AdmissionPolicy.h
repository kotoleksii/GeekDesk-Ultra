#pragma once
#include "DeploymentPolicy.h"
#include <stddef.h>

namespace geekdesk_loader {
constexpr uint32_t kMaxRequestBytes = 1024;
constexpr uint32_t kRequestMs = 30000;
constexpr uint32_t kIdleMs = 3000;
inline bool expired(uint32_t now, uint32_t start, uint32_t duration) {
    return uint32_t(now - start) >= duration;
}
inline bool equalBytes(const uint8_t* a, const uint8_t* b, size_t count) {
    uint8_t diff = 0;
    for (size_t i = 0; i < count; ++i) diff |= a[i] ^ b[i];
    return diff == 0;
}
inline bool admissible(const Facts& facts, uint32_t expected, uint32_t requested) {
    return expected >= 8 && requested == expected && appCapacityReported(facts, requested);
}
// Hash adapter supplies reset(), update(data, size), finish(out32).
// No persistence, no updater, no installation authorization.
template<class Hash> class Admission {
    Hash hash_;
    uint32_t expected_ = 0, received_ = 0;
    bool active_ = false, failed_ = true, firmware_ = true;
public:
    bool begin(const Facts& facts, uint32_t expected, uint32_t requested, bool firmware = true) {
        firmware_ = firmware;
        expected_ = expected; received_ = 0;
        active_ = firmware ? admissible(facts, expected, requested) :
            (expected == kFsBytes && requested == expected && flashSizeMatches(facts) &&
             loaderWithinBudget(facts) && requested <= facts.freeSketchBytes);
        failed_ = !active_;
        if (active_) hash_.reset();
        return active_;
    }
    bool feed(const uint8_t* bytes, size_t count) {
        if (!active_ || failed_ || !bytes || !count || count > expected_ - received_ ||
            (firmware_ && received_ == 0 && bytes[0] != 0xe9)) {
            failed_ = true; return false;
        }
        hash_.update(bytes, count);
        received_ += static_cast<uint32_t>(count);
        return true;
    }
    bool finish(const uint8_t* expectedDigest) {
        const bool complete = active_ && !failed_ && received_ == expected_ && expectedDigest;
        active_ = false; failed_ = true;
        if (!complete) return false;
        uint8_t actual[32]; hash_.finish(actual);
        return equalBytes(actual, expectedDigest, sizeof actual);
    }
};
}
