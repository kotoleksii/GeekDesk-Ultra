#pragma once
#include <cstddef>

namespace geekdesk {
// Keep the worst-case status snapshot and serialized response off the overflow path.
constexpr size_t localAdminStatusDocumentCapacity = 1408;
constexpr size_t localAdminJsonBodyCapacity = 768;
constexpr size_t localAdminHeaderCapacity = 512;
constexpr const char* localAdminFirmwareLabel = "Кандидат Stage 8C.53";
// Pool for a settings POST ({revision, settings{18 fields}}): at most 640 bytes on a 64-bit host, less on the 32-bit board.
constexpr size_t localAdminPostDocumentCapacity = 768;
// A settings POST carries every required field plus any of the optional switches, and nothing else.
constexpr size_t localAdminRequiredSettingsFields = 14, localAdminOptionalSettingsFields = 4;
constexpr bool localAdminSettingsShapeOk(size_t total, size_t optionalPresent) {
    return optionalPresent <= localAdminOptionalSettingsFields && total == localAdminRequiredSettingsFields + optionalPresent;
}
} // namespace geekdesk
