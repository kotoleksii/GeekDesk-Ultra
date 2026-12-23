#pragma once
#include "SettingsCore.h"
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace geekdesk {
struct PersistentState {
    Settings settings;
    uint32_t revision = 1;
    uint32_t sequence = 0;
    uint16_t warningUid = 0;
    bool warning = false;
};

namespace persistent_state {
constexpr size_t headerSize = 15;
constexpr size_t maxRecordSize = headerSize + 94;

inline uint32_t updateChecksum(uint32_t crc, const uint8_t* data, size_t size) {
    for (size_t i = 0; i < size; ++i) {
        crc ^= data[i];
        for (uint8_t bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ (0xedb88320UL & uint32_t(0 - (crc & 1)));
    }
    return crc;
}
inline uint32_t checksum(const uint8_t* data, size_t size) { return ~updateChecksum(0xffffffffUL, data, size); }
inline uint32_t checksumParts(const uint8_t* first, size_t firstSize, const uint8_t* second, size_t secondSize) {
    return ~updateChecksum(updateChecksum(0xffffffffUL, first, firstSize), second, secondSize);
}

inline void put16(uint8_t*& p, uint16_t v) { *p++ = uint8_t(v); *p++ = uint8_t(v >> 8); }
inline void put32(uint8_t*& p, uint32_t v) {
    *p++ = uint8_t(v); *p++ = uint8_t(v >> 8); *p++ = uint8_t(v >> 16); *p++ = uint8_t(v >> 24);
}
inline uint16_t get16(const uint8_t*& p) { uint16_t v = p[0] | (uint16_t(p[1]) << 8); p += 2; return v; }
inline uint32_t get32(const uint8_t*& p) {
    uint32_t v = uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
    p += 4; return v;
}

inline bool encode(const PersistentState& state, uint8_t* out, size_t capacity, size_t& written) {
    written = 0;
    if (!out || !state.revision || !state.sequence || !validSettings(state.settings) ||
        state.warningUid != state.settings.territory || (state.warning && !state.warningUid)) return false;
    const size_t cityLength = std::strlen(state.settings.city);
    const size_t payloadLength = 30 + cityLength;
    const size_t total = headerSize + payloadLength;
    if (capacity < total || total > maxRecordSize) return false;
    uint8_t* p = out;
    *p++ = 'G'; *p++ = 'D'; *p++ = 'S'; *p++ = '7'; *p++ = 2;
    put16(p, uint16_t(payloadLength)); put32(p, state.sequence); put32(p, 0);
    uint8_t* payload = p;
    put32(p, state.revision);
    put32(p, uint32_t(state.settings.latitude)); put32(p, uint32_t(state.settings.longitude));
    put16(p, state.settings.territory);
    *p++ = state.settings.dayBrightness; *p++ = state.settings.nightBrightness;
    *p++ = uint8_t((state.settings.nightEnabled ? 1 : 0) | (state.settings.rotate ? 2 : 0) | (state.settings.reduceMotion ? 4 : 0) |
                      (state.settings.weatherCard ? 0 : 8) | (state.settings.collegeCard ? 0 : 16) | (state.settings.minuteOfSilence ? 0 : 32));
    put16(p, state.settings.nightStart); put16(p, state.settings.nightEnd); put16(p, state.settings.rotationSeconds);
    *p++ = uint8_t(cityLength); std::memcpy(p, state.settings.city, cityLength); p += cityLength;
    *p++ = uint8_t(state.settings.face); *p++ = uint8_t(state.settings.nightFace); *p++ = state.settings.rotationSet;
    put16(p, state.warningUid); *p++ = state.warning ? 1 : 0;
    const uint32_t crc = checksumParts(out, 11, payload, payloadLength);
    out[11] = uint8_t(crc); out[12] = uint8_t(crc >> 8); out[13] = uint8_t(crc >> 16); out[14] = uint8_t(crc >> 24);
    written = total;
    return true;
}

inline bool decode(const uint8_t* bytes, size_t size, PersistentState& out) {
    if (!bytes || size < headerSize + 28 || size > maxRecordSize ||
        bytes[0] != 'G' || bytes[1] != 'D' || bytes[2] != 'S' || bytes[3] != '7' || (bytes[4] != 1 && bytes[4] != 2)) return false;
    const bool extended = bytes[4] == 2;
    const uint8_t* h = bytes + 5;
    const uint16_t payloadLength = get16(h);
    const uint32_t sequence = get32(h), storedCrc = get32(h);
    if (size != headerSize + payloadLength || payloadLength < 28 || payloadLength > (extended ? 94 : 91) || !sequence ||
        checksumParts(bytes, 11, bytes + headerSize, payloadLength) != storedCrc) return false;
    const uint8_t* p = bytes + headerSize;
    PersistentState candidate;
    candidate.revision = get32(p);
    candidate.settings.latitude = int32_t(get32(p)); candidate.settings.longitude = int32_t(get32(p));
    candidate.settings.territory = get16(p);
    candidate.settings.dayBrightness = *p++; candidate.settings.nightBrightness = *p++;
    const uint8_t flags = *p++;
    if (flags & 0xc0) return false;
    candidate.settings.nightEnabled = (flags & 1) != 0; candidate.settings.rotate = (flags & 2) != 0; candidate.settings.reduceMotion = (flags & 4) != 0;
    // Cards and the minute of silence are stored inverted so that an old record keeps everything on.
    candidate.settings.weatherCard = (flags & 8) == 0; candidate.settings.collegeCard = (flags & 16) == 0; candidate.settings.minuteOfSilence = (flags & 32) == 0;
    candidate.settings.nightStart = get16(p); candidate.settings.nightEnd = get16(p); candidate.settings.rotationSeconds = get16(p);
    const uint8_t cityLength = *p++;
    if (!cityLength || cityLength > sizeof(candidate.settings.city) - 1 || payloadLength != (extended ? 30 : 27) + cityLength) return false;
    if (std::memchr(p, 0, cityLength)) return false;
    std::memcpy(candidate.settings.city, p, cityLength); candidate.settings.city[cityLength] = 0; p += cityLength;
    if (extended) { candidate.settings.face = static_cast<Face>(*p++); candidate.settings.nightFace = static_cast<Face>(*p++); candidate.settings.rotationSet = *p++; }
    candidate.warningUid = get16(p);
    const uint8_t warning = *p++;
    if (warning > 1 || p != bytes + size) return false;
    candidate.warning = warning != 0; candidate.sequence = sequence;
    if (!candidate.revision || !validSettings(candidate.settings) || candidate.warningUid != candidate.settings.territory ||
        (candidate.warning && !candidate.warningUid)) return false;
    out = candidate;
    return true;
}
} // namespace persistent_state
} // namespace geekdesk
