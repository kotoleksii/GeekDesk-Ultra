#pragma once
#include "AlertState.h"
#include "NetworkScheduler.h"
#include "SettingsCore.h"
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace geekdesk {
constexpr uint16_t alertsInUaZaporizhzhiaUid = 12;
constexpr char alertsInUaMapUrl[] = "https://api.alerts.in.ua/v2/iot/active_air_raid_alerts.json";

inline bool validOptionalAlertsInUaToken(const char* value) {
    if (!value) return false;
    for (size_t i = 0; i <= 256; ++i) {
        const unsigned char c = static_cast<unsigned char>(value[i]);
        if (!c) return true;
        if (i == 256 || c < 33 || c > 126) return false;
    }
    return false;
}

class AlertsInUaDecoder {
public:
    static constexpr size_t maxBody = 4096;

    // The v2 map is indexed directly by location UID. A leading space is data,
    // because spaces mark unassigned UIDs; never trim the map before indexing it.
    static Observation decode(const char* body, size_t size,
                              uint16_t uid = alertsInUaZaporizhzhiaUid,
                              ThreatLevel* level = nullptr) {
        if (level) *level = ThreatLevel::Unknown;
        if (!body || !size || size > maxBody) return Observation::Unknown;

        size_t jsonStart = 0;
        while (jsonStart < size && (body[jsonStart] == ' ' || body[jsonStart] == '\t' || body[jsonStart] == '\r' || body[jsonStart] == '\n')) ++jsonStart;
        const char* map = body;
        size_t mapSize = size;
        if (jsonStart < size && body[jsonStart] == '"') {
            size_t end = jsonStart + 1;
            while (end < size && body[end] != '"') {
                const unsigned char c = static_cast<unsigned char>(body[end]);
                if (c < 0x20 || c == '\\') return Observation::Unknown;
                ++end;
            }
            if (end == size) return Observation::Unknown;
            size_t tail = end + 1;
            while (tail < size && (body[tail] == ' ' || body[tail] == '\t' || body[tail] == '\r' || body[tail] == '\n')) ++tail;
            if (tail != size) return Observation::Unknown;
            map = body + jsonStart + 1;
            mapSize = end - jsonStart - 1;
        }

        if (size_t(uid) >= mapSize) return Observation::Unknown;
        for (size_t i = 0; i < mapSize; ++i) {
            const char c = map[i];
            if (c != 'N' && c != 'R' && c != 'Y' && c != 'P' && c != ' ') return Observation::Unknown;
        }
        switch (map[uid]) {
            case 'N': return Observation::Clear;
            case 'R': if (level) *level = ThreatLevel::Red; return Observation::Active;
            case 'Y': if (level) *level = ThreatLevel::Yellow; return Observation::Preliminary;
            case 'P': return Observation::Partial;
            default: return Observation::Unknown; // Space means the UID is unassigned.
        }
    }
};

enum class AlertsInUaBodyFraming : uint8_t { Invalid, ContentLength, CloseDelimited };

inline AlertsInUaBodyFraming classifyAlertsInUaBodyFraming(bool hasContentLength,
                                                            const char* contentLength,
                                                            int parsedLength,
                                                            bool hasTransferEncoding) {
    if (hasTransferEncoding) return AlertsInUaBodyFraming::Invalid;
    if (!hasContentLength) {
        return parsedLength == -1 ? AlertsInUaBodyFraming::CloseDelimited : AlertsInUaBodyFraming::Invalid;
    }
    if (!contentLength || !contentLength[0] || parsedLength <= 0) return AlertsInUaBodyFraming::Invalid;

    uint32_t declared = 0;
    for (const char* p = contentLength; *p; ++p) {
        const unsigned char c = static_cast<unsigned char>(*p);
        if (c < '0' || c > '9') return AlertsInUaBodyFraming::Invalid;
        const uint32_t digit = uint32_t(c - '0');
        if (declared > (4096U - digit) / 10U) return AlertsInUaBodyFraming::Invalid;
        declared = declared * 10U + digit;
    }
    return declared == static_cast<uint32_t>(parsedLength)
        ? AlertsInUaBodyFraming::ContentLength
        : AlertsInUaBodyFraming::Invalid;
}

struct AlertHttpResult {
    bool verifiedTls, exactEndpoint, completeBody;
    uint16_t status;
    bool cacheAgeKnown;
    uint32_t cacheAgeSeconds;
};
struct AlertPoll {
    uint64_t schedulerId, observationId, started, deadline;
    uint16_t territory;
};

class AlertService {
public:
    void disable() { territory_ = 0; state_.resetTerritory(); pending_ = {}; received_ = 0; hasReceipt_ = false; }
    bool configure(uint16_t territory) {
        if (territory && !trustedTerritory(territory)) return false;
        if (territory != territory_) {
            state_.resetTerritory(); pending_ = {}; received_ = 0; hasReceipt_ = false;
        }
        territory_ = territory;
        return true;
    }
    AlertPoll begin(const Request& job, uint64_t now) {
        if (!hasRegion() || pending_.schedulerId || job.job != Job::Alert || !job.id || job.deadline <= now) return {};
        pending_ = {job.id, state_.beginRequest(), now, job.deadline, territory_};
        return pending_;
    }
    bool complete(const AlertPoll& poll, const AlertHttpResult& http, const char* body, size_t size, uint64_t now) {
        if (!matches(poll)) return false;
        const auto id = pending_.observationId;
        pending_ = {};
        if (now < poll.started || now >= poll.deadline || !http.verifiedTls || !http.exactEndpoint || !http.completeBody ||
            http.status != 200 || (http.cacheAgeKnown && http.cacheAgeSeconds != 0) || !body || !size || size > AlertsInUaDecoder::maxBody) {
            state_.fail(id); return false;
        }
        ThreatLevel level = ThreatLevel::Unknown;
        const auto obs = AlertsInUaDecoder::decode(body, size, alertsInUaZaporizhzhiaUid, &level);
        if (obs == Observation::Unknown) { state_.fail(id); return false; }
        if (!state_.accept(id, obs, now, level)) return false;
        hasReceipt_ = true; received_ = now;
        return true;
    }
    bool fail(const AlertPoll& poll) {
        if (!matches(poll)) return false;
        const auto id = pending_.observationId; pending_ = {}; return state_.fail(id);
    }
    void disconnected() { pending_ = {}; state_.disconnected(); }
    bool restoreWarning(uint16_t territory) {
        if (!hasRegion() || territory != territory_ || pending_.schedulerId || hasReceipt_) return false;
        state_.restoreWarning(); return true;
    }
    View view(uint64_t now) { return state_.view(now); }
    uint16_t territory() const { return territory_; }
    bool hasRegion() const { return trustedTerritory(territory_); }
    bool lastReceipt(uint64_t& time) const { if (!hasReceipt_) return false; time = received_; return true; }
private:
    bool matches(const AlertPoll& p) const {
        return pending_.schedulerId && p.schedulerId == pending_.schedulerId && p.observationId == pending_.observationId &&
            p.territory == pending_.territory && p.started == pending_.started && p.deadline == pending_.deadline;
    }
    uint16_t territory_ = 0;
    AlertState state_;
    AlertPoll pending_{};
    uint64_t received_ = 0; bool hasReceipt_ = false;
};
} // namespace geekdesk
