#pragma once
#include <cstdint>
namespace geekdesk {
enum class Job : uint8_t { None, Alert, Weather };
struct Request { Job job; uint64_t id; uint64_t deadline; };
// Do not start a potentially blocking LocalAdmin TLS transaction inside a live
// runtime job or when it could consume the alert request's reserved window.
inline bool localAdminWindowSafe(bool runtimeBusy, bool alertTransportReady,
                                 uint64_t alertDueInMs, uint64_t transactionBudgetMs) {
    return !runtimeBusy && (!alertTransportReady || alertDueInMs > transactionBudgetMs);
}
class NetworkScheduler {
public:
    // Deadlines are cancellation requests, not evidence that a socket is closed.
    Request start(uint64_t now, bool online, bool tlsTimeReady, bool alertEnabled = true) {
        if (!online || !tlsTimeReady || active_.job != Job::None) return idle();
        Job job = Job::None;
        if (alertEnabled && now >= alertDue_) job = Job::Alert;
        else if (now >= weatherDue_ && (!alertEnabled || alertDueIn(now) >= weatherBudgetMs)) job = Job::Weather;
        if (job == Job::None) return idle();
        cancelled_ = false;
        active_ = {job, ++serial_, now + (job == Job::Alert ? alertBudgetMs : weatherBudgetMs)};
        return active_;
    }
    bool shouldCancel(uint64_t now, bool online) const {
        return active_.job != Job::None && (cancelled_ || !online || now >= active_.deadline);
    }
    // Called only after the adapter has closed the transport and released TLS buffers.
    bool finish(uint64_t id, uint64_t now, bool success) {
        if (!id || id != active_.id || active_.job == Job::None) return false;
        success = success && !cancelled_ && now < active_.deadline;
        if (active_.job == Job::Alert) { alertFinished_ = now; schedule(now, success, alertFailures_, alertDue_, 15000, 120000); }
        else { weatherFinished_ = now; schedule(now, success, weatherFailures_, weatherDue_, 900000, 900000); }
        active_ = idle(); cancelled_ = false;
        return true;
    }
    // Latch a known disconnect until transport closure, even after a fast reconnect.
    void disconnected() { if (active_.job != Job::None) cancelled_ = true; }
    // Healthy caches refresh after reconnect; failed jobs retain their backoff.
    void reconnected(uint64_t now) {
        if (!alertFailures_) expedite(now, alertFinished_, alertDue_);
        if (!weatherFailures_) expedite(now, weatherFinished_, weatherDue_);
    }
    // New scope is not governed by the previous scope's cache or failure history.
    void alertScopeChanged(uint64_t now) { alertDue_ = now; alertFailures_ = 0; }
    void weatherScopeChanged(uint64_t now) { weatherDue_ = now; weatherFailures_ = 0; }
    Request active() const { return active_; }
    uint64_t alertDueIn(uint64_t now) const { return alertDue_ > now ? alertDue_ - now : 0; }
    static constexpr uint64_t alertBudgetMs = 8000;
    static constexpr uint64_t weatherBudgetMs = 10000;
private:
    static void expedite(uint64_t now, uint64_t finished, uint64_t& due) {
        const uint64_t earliest = finished + 5000;
        const uint64_t candidate = now > earliest ? now : earliest;
        if (candidate < due) due = candidate;
    }
    static Request idle() { return {Job::None, 0, 0}; }
    static void schedule(uint64_t now, bool ok, uint8_t& failures, uint64_t& due, uint64_t period, uint64_t cap) {
        if (ok) { failures = 0; due = now + period; return; }
        if (failures < 7) ++failures;
        const uint64_t delay = 15000ULL << (failures - 1);
        due = now + (delay < cap ? delay : cap);
    }
    uint64_t serial_ = 0, alertDue_ = 0, weatherDue_ = 0;
    uint64_t alertFinished_ = 0, weatherFinished_ = 0;
    bool cancelled_ = false;
    uint8_t alertFailures_ = 0, weatherFailures_ = 0;
    Request active_ = {Job::None, 0, 0};
};
} // namespace geekdesk
