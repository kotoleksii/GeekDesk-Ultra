#pragma once
#include "AlertState.h"
#include <cstdint>

namespace geekdesk {
// Coalesce observations, keep failed writes pending, and bound flash retry frequency.
// Store must expose state(), writeUncertain(), and setWarning(uid, warning). The caller owns diagnostics.
class WarningPersistence {
public:
    enum class Result : uint8_t { Idle, Saved, Failed };
    static constexpr uint32_t retryMs = 5000, maxRetryMs = 60000;
    bool pending() const { return pending_; }

    template <typename Store>
    Result sync(uint16_t uid, const View& view, uint64_t now, Store& store) {
        if (uid != uid_) {
            uid_ = uid;
            pending_ = false;
            retryAt_ = 0;
            delayMs_ = retryMs;
        }
        if (!uid || store.state().settings.territory != uid) {
            pending_ = false;
            return Result::Idle;
        }
        if (view.current && view.state == State::Clear) {
            desired_ = false; pending_ = true;
        } else if (view.warning && view.previouslyActive) {
            desired_ = true; pending_ = true;
        }
        if (!pending_) return Result::Idle;
        const auto& saved = store.state();
        if (saved.warningUid == uid && saved.warning == desired_ && !store.writeUncertain()) {
            pending_ = false; retryAt_ = 0; delayMs_ = retryMs;
            return Result::Idle;
        }
        if (now < retryAt_) return Result::Idle;
        if (!store.setWarning(uid, desired_)) {
            retryAt_ = now + delayMs_;
            delayMs_ = delayMs_ >= maxRetryMs / 2 ? maxRetryMs : delayMs_ * 2;
            return Result::Failed;
        }
        pending_ = false; retryAt_ = 0; delayMs_ = retryMs;
        return Result::Saved;
    }

private:
    uint16_t uid_ = 0;
    bool desired_ = false, pending_ = false;
    uint64_t retryAt_ = 0;
    uint32_t delayMs_ = retryMs;
};
} // namespace geekdesk
