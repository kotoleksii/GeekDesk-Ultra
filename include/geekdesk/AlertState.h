#pragma once
#include <cstdint>

namespace geekdesk {
// Transport-independent policy. One request in flight, one configured territory.
// The caller supplies a boot-relative, non-decreasing 64-bit monotonic clock.
enum class Observation : uint8_t { Unknown, Clear, Active, Partial, Preliminary };
enum class State : uint8_t { Unknown, Clear, Active, Partial, Preliminary };
// Severity is independent of territorial scope and observation freshness.
enum class ThreatLevel : uint8_t { Unknown, Yellow, Red };
struct View {
    State state;
    bool current;
    bool warning;
    bool previouslyActive;
    State lastKnown;
    ThreatLevel level; // Last observed level; current tells whether it is fresh.
    View(State s, bool c, bool w, bool active, State known = State::Unknown, ThreatLevel severity = ThreatLevel::Unknown)
        : state(s), current(c), warning(w), previouslyActive(active),
          lastKnown(known == State::Unknown ? s : known), level(severity) {}
};
class AlertState {
public:
    explicit AlertState(uint64_t ttlMs = 60000) : ttl_(ttlMs) {}
    // A persisted warning is a historical observation, never a fresh observation.
    void restoreWarning() { warning_ = true; last_ = State::Active; level_ = ThreatLevel::Unknown; fresh_ = false; }
    // Changing territory invalidates observations and pending responses.
    void resetTerritory() { pending_ = 0; fresh_ = false; warning_ = false; last_ = State::Unknown; level_ = ThreatLevel::Unknown; }
    uint64_t beginRequest() { pending_ = ++serial_; return pending_; }
    // The adapter must validate TLS, HTTP status, schema, territory and any source timestamp.
    // A clear observation requires a documented, explicit negative result for the selected scope.
    bool accept(uint64_t request, Observation obs, uint64_t now, ThreatLevel level = ThreatLevel::Unknown) {
        if (!consume(request)) return false;
        if (obs == Observation::Unknown) { fresh_ = false; return true; }
        switch (obs) {
            case Observation::Active: last_ = State::Active; warning_ = true; break;
            case Observation::Clear: last_ = State::Clear; warning_ = false; break;
            case Observation::Partial: last_ = State::Partial; break;
            case Observation::Preliminary: last_ = State::Preliminary; break;
            default: fresh_ = false; return true;
        }
        // A child-only observation cannot classify a retained whole-scope warning.
        level_ = (obs == Observation::Active || obs == Observation::Preliminary || (obs == Observation::Partial && !warning_)) ? level : ThreatLevel::Unknown;
        received_ = now;
        fresh_ = true;
        return true;
    }
    bool fail(uint64_t request) {
        if (!consume(request)) return false;
        fresh_ = false;
        return true;
    }
    // Call immediately on known loss of connectivity; discard in-flight results.
    void disconnected() { pending_ = 0; fresh_ = false; }
    View view(uint64_t now) {
        if (fresh_ && (now < received_ || now - received_ >= ttl_)) fresh_ = false;
        if (!fresh_) return {State::Unknown, false, warning_ || last_ == State::Partial || last_ == State::Preliminary, warning_, last_, level_};
        return {last_, true, warning_ || last_ == State::Partial || last_ == State::Preliminary, warning_, last_, level_};
    }
private:
    bool consume(uint64_t request) {
        if (!request || request != pending_) return false;
        pending_ = 0;
        return true;
    }
    uint64_t ttl_, serial_ = 0, pending_ = 0, received_ = 0;
    State last_ = State::Unknown;
    ThreatLevel level_ = ThreatLevel::Unknown;
    bool fresh_ = false, warning_ = false;
};
} // namespace geekdesk
