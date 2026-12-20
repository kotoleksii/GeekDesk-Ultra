#pragma once
#include "LoaderPolicy.h"
namespace geekdesk_loader {
// Candidate 4m1m linker layout, not a measurement of the factory device.
constexpr uint32_t kSectorBytes = 4096u;
constexpr uint32_t kFsStart = 0x300000u;
constexpr uint32_t kFsEnd = 0x3fa000u;
constexpr uint32_t kFsBytes = kFsEnd - kFsStart;
constexpr uint32_t kEepromStart = 0x3fb000u;
constexpr uint32_t kRfStart = 0x3fc000u;
constexpr uint32_t roundSector(uint32_t n) { return (n + kSectorBytes - 1u) & ~(kSectorBytes - 1u); }
struct Range { uint32_t start; uint32_t end; };
struct DeploymentPlan { Range loader; Range appStage; Range fsStage; Range fsTarget; bool valid; };
inline DeploymentPlan planDeployment(const Facts& f, uint32_t appBytes, uint32_t fsBytes) {
    DeploymentPlan p{};
    if (appBytes < 8 || !appCapacityReported(f, appBytes) || fsBytes != kFsBytes || fsBytes > f.freeSketchBytes) return p;
    const uint32_t appRounded = roundSector(appBytes);
    const uint32_t loaderRounded = roundSector(f.sketchBytes);
    // Both payloads fit simultaneously in separate staging ranges below LittleFS.
    if (appRounded + fsBytes > f.freeSketchBytes || appRounded + fsBytes > kFsStart || loaderRounded > kFsStart - appRounded - fsBytes) return p;
    p.loader = {0, loaderRounded};
    p.appStage = {kFsStart - appRounded, kFsStart};
    p.fsStage = {p.appStage.start - fsBytes, p.appStage.start};
    p.fsTarget = {kFsStart, kFsEnd};
    p.valid = true;
    return p;
}
// Only the inferred factory filesystem may be exported. Never expose SDK sectors.
constexpr uint32_t kFactoryFsStart = 0x100000u;
constexpr uint32_t kFactoryFsBytes = kFsEnd - kFactoryFsStart;
constexpr uint32_t kFactoryReadChunk = 16384u;
constexpr uint32_t kFactoryReadChunks = (kFactoryFsBytes + kFactoryReadChunk - 1u) / kFactoryReadChunk;
inline bool factoryReadRange(uint32_t index, Range& out) {
    out = {0, 0};
    if (index >= kFactoryReadChunks) return false;
    const uint32_t start = kFactoryFsStart + index * kFactoryReadChunk;
    const uint32_t left = kFsEnd - start;
    out = {start, start + (left < kFactoryReadChunk ? left : kFactoryReadChunk)};
    return true;
}
// Candidate geometry alone cannot authorize a write or a reboot.
inline bool deploymentAllowed(const DeploymentPlan&) { return false; }
}
