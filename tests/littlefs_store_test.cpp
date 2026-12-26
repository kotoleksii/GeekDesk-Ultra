#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include "geekdesk/LittleFsStateStore.h"

using namespace geekdesk;

FakeLittleFS LittleFS;
namespace {
unsigned checks = 0;
void check(bool value, const char* name) {
    ++checks;
    if (!value) { std::cerr << "FAIL: " << name << '\n'; std::exit(1); }
}
}

int main() {
    LittleFS.clear();
    LittleFsStateStore empty;
    check(empty.begin(), "empty filesystem opens without formatting");
    check(empty.status() == StorageStatus::Empty, "first boot explicitly classified");
    check(!empty.recovered(), "empty filesystem is not reported as corruption");
    check(empty.state().sequence == 0 && empty.state().revision == 1, "empty filesystem uses safe defaults");

    Settings first = empty.state().settings;
    first.city[0] = 'K'; first.city[1] = 'y'; first.city[2] = 'i'; first.city[3] = 'v'; first.city[4] = 0;
    first.territory = 12; first.dayBrightness = 70;
    check(empty.commit(first, 2), "first snapshot commits");
    check(empty.state().sequence == 1 && LittleFS.exists("/gd-state-a.bin"), "first snapshot uses slot A");
    check(empty.setWarning(12, true), "active warning commits");
    check(empty.state().sequence == 2 && LittleFS.exists("/gd-state-b.bin"), "second snapshot uses slot B");

    Settings newest = first; newest.dayBrightness = 60; newest.face=Face::Analog; newest.nightFace=Face::Modular; newest.rotationSet=1;
    check(empty.commit(newest, 3), "newer settings commit");
    check(empty.state().sequence == 3 && sameSettings(empty.state().settings, newest), "slot A rotates and becomes newest");

    LittleFsStateStore latest;
    check(latest.begin(), "valid dual-slot filesystem reopens");
    check(latest.status() == StorageStatus::Healthy, "valid slots classified healthy");
    check(latest.state().sequence == 3 && sameSettings(latest.state().settings, newest), "highest valid sequence wins");
    check(latest.state().warning && latest.state().warningUid == 12, "active warning remains in newest record");

    LittleFS.corrupt("/gd-state-a.bin", persistent_state::headerSize);
    LittleFsStateStore fallback;
    check(fallback.begin(), "filesystem reopens with damaged newest slot");
    check(fallback.status() == StorageStatus::Recovered, "single valid slot classified recovered");
    check(fallback.recovered(), "damaged slot is reported");
    check(fallback.state().sequence == 2 && sameSettings(fallback.state().settings, first), "older valid slot is restored");
    check(fallback.state().warning && fallback.state().warningUid == 12, "fallback preserves historical warning");

    Settings attempted = first; attempted.dayBrightness = 50;
    LittleFS.limitNextWrite(8);
    check(!fallback.commit(attempted, 3), "short write is rejected before commit");
    check(fallback.state().sequence == 2 && sameSettings(fallback.state().settings, first), "failed write leaves live state unchanged");
    check(fallback.writeUncertain(), "failed write signals uncertainty");

    LittleFsStateStore afterInterruption;
    check(afterInterruption.begin(), "filesystem reopens after interrupted write");
    check(afterInterruption.recovered(), "interrupted slot is reported");
    check(afterInterruption.state().sequence == 2 && afterInterruption.state().warning, "interrupted write retains older valid state");

    check(afterInterruption.commit(attempted, 3), "write retries into damaged slot");
    LittleFsStateStore retry;
    check(retry.begin(), "filesystem reopens after retry");
    check(retry.state().sequence == 3 && retry.state().settings.dayBrightness == 50, "successful retry becomes newest");
    check(retry.state().warning && retry.state().warningUid == 12, "successful retry retains active warning");

    LittleFS.corrupt("/gd-state-a.bin", persistent_state::headerSize);
    LittleFS.corrupt("/gd-state-b.bin", persistent_state::headerSize);
    LittleFsStateStore bothDamaged;
    check(!bothDamaged.begin(), "both damaged records block provisioning");
    check(bothDamaged.status() == StorageStatus::Corrupt, "both damaged records explicitly classified");
    check(bothDamaged.recovered(), "both damaged records are reported");
    check(bothDamaged.state().sequence == 0 && !bothDamaged.state().warning, "both damaged records fall back to unknown safe defaults");
    check(bothDamaged.state().settings.territory == 0, "recovery does not infer a territory or clear state");

    check(!bothDamaged.commit(first, 2), "corrupt storage rejects settings writes");
    check(!bothDamaged.setWarning(12, true), "corrupt storage rejects warning writes");
    check(LittleFS.exists("/gd-state-a.bin") && LittleFS.exists("/gd-state-b.bin"), "damaged slots retained");
    LittleFsStateStore stillDamaged;
    check(!stillDamaged.begin(), "reboot cannot convert corruption to first boot");

    // A successful rewrite of the previously known value reconciles an uncertain slot.
    LittleFS.clear(); LittleFsStateStore repair;
    check(repair.begin() && repair.commit(first, 2), "repair fixture initialized");
    LittleFS.limitNextWrite(8);
    check(!repair.setWarning(12, true) && repair.writeUncertain(), "failed warning write uncertain");
    check(repair.setWarning(12, false) && !repair.writeUncertain() && repair.state().sequence == 2, "equal warning value rewrites uncertain slot");
    LittleFsStateStore repaired;
    check(repaired.begin() && repaired.status() == StorageStatus::Healthy && !repaired.state().warning, "reconciled slots recover correctly");

    // An unchanged retry must replace a possibly newer, unconfirmed settings record.
    LittleFS.clear(); LittleFsStateStore uncertain; SettingsController controller; ChangeSet changes;
    check(uncertain.begin(), "settings reconciliation fixture initialized");
    Settings changed = controller.current(); changed.dayBrightness = 60;
    LittleFS.failNextRead();
    check(controller.save(changed, 1, uncertain, changes) == SaveResult::StorageError && uncertain.writeUncertain(),
          "failed settings write is reported as uncertain");
    LittleFsStateStore unconfirmed;
    check(unconfirmed.begin() && sameSettings(unconfirmed.state().settings, changed),
          "failed readback can leave the new record on disk");
    check(controller.save(controller.current(), 1, uncertain, changes) == SaveResult::Saved && !uncertain.writeUncertain(),
          "unchanged retry rewrites the uncertain slot");
    LittleFsStateStore settingsReopened;
    check(settingsReopened.begin() && settingsReopened.state().revision == 2 &&
          sameSettings(settingsReopened.state().settings, controller.current()), "reconciled settings survive restart");

    // A valid record in the wrong slot is not a safe overwrite target.
    LittleFS.clear();
    PersistentState wrong; wrong.sequence = 2;
    uint8_t bytes[persistent_state::maxRecordSize]; size_t size = 0;
    check(persistent_state::encode(wrong, bytes, sizeof(bytes), size), "wrong-slot fixture encodes");
    File file = LittleFS.open("/gd-state-a.bin", "w");
    check(file.write(bytes, size) == size, "wrong-slot fixture written"); file.close();
    LittleFsStateStore wrongSlot;
    check(!wrongSlot.begin() && wrongSlot.status() == StorageStatus::Corrupt, "wrong sequence parity rejected");
    std::cout << checks << " LittleFS store checks passed\n";
    return 0;
}
