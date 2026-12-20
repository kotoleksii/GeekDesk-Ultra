#pragma once
#include <stdint.h>

namespace geekdesk_loader {
constexpr uint32_t kFlashBytes = 4u * 1024u * 1024u;
constexpr uint32_t kLoaderBudget = 300u * 1024u;
constexpr uint32_t kAppBudget = 1044464u;

struct Facts {
    uint32_t physicalFlash;
    uint32_t configuredFlash;
    uint32_t sketchBytes;
    uint32_t freeSketchBytes;
    uint32_t freeHeap;
};

inline bool validApKey(const char* key) {
    if (!key) return false;
    // Exactly 32 lowercase hex characters generated from 128 random bits.
    for (unsigned i = 0; i < 32; ++i) {
        const char c = key[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    }
    return key[32] == '\0';
}

inline bool flashSizeMatches(const Facts& f) {
    return f.physicalFlash == kFlashBytes && f.configuredFlash == kFlashBytes;
}

inline bool loaderWithinBudget(const Facts& f) {
    return f.sketchBytes > 0 && f.sketchBytes <= kLoaderBudget;
}

inline bool appCapacityReported(const Facts& f, uint32_t bytes) {
    // SDK-reported free space is only a necessary condition, not authorization.
    return flashSizeMatches(f) && loaderWithinBudget(f) && bytes > 0 &&
           bytes <= kAppBudget && bytes <= f.freeSketchBytes;
}

inline bool installationAllowed(const Facts&) { return false; }
}  // namespace geekdesk_loader
