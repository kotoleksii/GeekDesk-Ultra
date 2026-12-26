#pragma once
#include "PersistentState.h"
#ifdef ARDUINO_ARCH_ESP8266
#include <Arduino.h>
#include <LittleFS.h>

namespace geekdesk {
enum class StorageStatus : uint8_t { Unavailable, Empty, Healthy, Recovered, Corrupt };
class LittleFsStateStore final : public SettingsStore {
public:
    bool begin() {
        loaded_ = false;
        writeUncertain_ = false;
        state_ = PersistentState{};
        PersistentState a, b;
        const bool existsA = LittleFS.exists("/gd-state-a.bin");
        const bool existsB = LittleFS.exists("/gd-state-b.bin");
        const bool hasA = read("/gd-state-a.bin", a) && (a.sequence & 1);
        const bool hasB = read("/gd-state-b.bin", b) && !(b.sequence & 1);
        if (!hasA && !hasB) {
            status_ = existsA || existsB ? StorageStatus::Corrupt : StorageStatus::Empty;
            // Never overwrite damaged records with defaults or provision over them.
            if (status_ == StorageStatus::Corrupt) return false;
        } else {
            state_ = hasB && (!hasA || b.sequence > a.sequence) ? b : a;
            const bool degraded = (existsA && !hasA) || (existsB && !hasB) ||
                (state_.sequence > 1 && (!hasA || !hasB)) ||
                (hasA && hasB && (state_.sequence - (a.sequence < b.sequence ? a.sequence : b.sequence) != 1));
            status_ = degraded ? StorageStatus::Recovered : StorageStatus::Healthy;
        }
        loaded_ = true;
        return true;
    }

    const PersistentState& state() const { return state_; }
    StorageStatus status() const { return status_; }
    bool writeUncertain() const override { return writeUncertain_; }
    bool recovered() const { return status_ == StorageStatus::Recovered || status_ == StorageStatus::Corrupt; }

    bool commit(const Settings& settings, uint32_t revision) override {
        if (!loaded_ || revision != state_.revision + 1 || !revision || !validSettings(settings)) return false;
        PersistentState next = state_;
        next.settings = settings; next.revision = revision;
        if (settings.territory != state_.settings.territory) {
            next.warningUid = settings.territory; next.warning = false;
        }
        return writeNext(next);
    }

    bool setWarning(uint16_t uid, bool warning) {
        if (!loaded_ || uid != state_.settings.territory || (warning && !uid)) return false;
        if (!writeUncertain_ && state_.warningUid == uid && state_.warning == warning) return true;
        PersistentState next = state_; next.warningUid = uid; next.warning = warning;
        return writeNext(next);
    }

private:
    static bool read(const char* path, PersistentState& out) {
        File file = LittleFS.open(path, "r");
        if (!file) return false;
        const size_t size = file.size();
        if (size < persistent_state::headerSize || size > persistent_state::maxRecordSize) { file.close(); return false; }
        uint8_t bytes[persistent_state::maxRecordSize];
        const size_t got = file.read(bytes, size); file.close();
        return got == size && persistent_state::decode(bytes, size, out);
    }

    bool writeNext(PersistentState& next) {
        if (state_.sequence == UINT32_MAX) return false;
        next.sequence = state_.sequence + 1;
        uint8_t bytes[persistent_state::maxRecordSize]; size_t size = 0;
        if (!persistent_state::encode(next, bytes, sizeof(bytes), size)) return false;
        const char* path = (next.sequence & 1) ? "/gd-state-a.bin" : "/gd-state-b.bin";
        // An unsuccessful readback can leave a valid newer record on disk.
        writeUncertain_ = true;
        File file = LittleFS.open(path, "w");
        if (!file) return false;
        const size_t written = file.write(bytes, size); file.flush(); file.close();
        if (written != size) return false;
        PersistentState checked;
        if (!read(path, checked) || checked.sequence != next.sequence || checked.revision != next.revision ||
            checked.warningUid != next.warningUid || checked.warning != next.warning ||
            !sameSettings(checked.settings, next.settings)) return false;
        state_ = checked;
        writeUncertain_ = false;
        return true;
    }

    PersistentState state_{};
    bool loaded_ = false, writeUncertain_ = false;
    StorageStatus status_ = StorageStatus::Unavailable;
};
} // namespace geekdesk
#endif
