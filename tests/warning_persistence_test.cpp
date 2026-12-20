#include "geekdesk/WarningPersistence.h"
#include "geekdesk/PersistentState.h"
#include <cstdlib>
#include <iostream>
using namespace geekdesk;
using Result = WarningPersistence::Result;
struct Store {
    PersistentState saved;
    bool fail = false, uncertain = false;
    unsigned attempts = 0;
    bool writeUncertain() const { return uncertain; }
    const PersistentState& state() const { return saved; }
    bool setWarning(uint16_t uid, bool value) {
        ++attempts;
        if (fail) return false;
        saved.warningUid = uid; saved.warning = value; uncertain = false; return true;
    }
};
unsigned checks = 0;
void check(bool ok, const char* label) {
    if (!ok) { std::cerr << "FAIL: " << label << '\n'; std::exit(1); }
    ++checks; std::cout << "PASS: " << label << '\n';
}
int main() {
    Store store; store.saved.settings.territory = store.saved.warningUid = 12;
    WarningPersistence policy;
    View active(State::Active, true, true, true);
    View clear(State::Clear, true, false, false);
    View unknown(State::Unknown, false, false, false);
    View historical(State::Unknown, false, true, true);
    View partial(State::Partial, true, true, false);
    check(policy.sync(12, unknown, 0, store) == Result::Idle && !store.attempts, "unknown does not write");
    check(policy.sync(12, partial, 1, store) == Result::Idle && !store.attempts, "partial alone does not persist active");
    store.fail = true;
    check(policy.sync(12, active, 10, store) == Result::Failed && store.attempts == 1, "active persistence failure is reported");
    for (uint64_t t = 11; t < 5010; t += 100) policy.sync(12, historical, t, store);
    check(store.attempts == 1, "failed write is rate limited across frames");
    store.fail = false;
    check(policy.sync(12, historical, 5010, store) == Result::Saved && store.saved.warning && store.attempts == 2, "historical warning retries at deadline");
    check(policy.sync(12, active, 5011, store) == Result::Idle && store.attempts == 2, "unchanged active causes no flash write");
    store.fail = true;
    check(policy.sync(12, clear, 6000, store) == Result::Failed && store.saved.warning, "failed clear preserves saved warning");
    check(policy.sync(12, unknown, 10999, store) == Result::Idle, "pending clear survives stale data without early retry");
    store.fail = false;
    check(policy.sync(12, unknown, 11000, store) == Result::Saved && !store.saved.warning, "previously verified clear retries even when data expires");
    store.fail = true;
    check(policy.sync(12, active, 12000, store) == Result::Failed, "second active failure");
    const unsigned attempts = store.attempts;
    check(policy.sync(12, clear, 12001, store) == Result::Idle, "new clear supersedes obsolete failed active");
    check(policy.sync(12, unknown, 18000, store) == Result::Idle && store.attempts == attempts, "obsolete active never retries");
    check(policy.sync(12, active, 19000, store) == Result::Failed, "new active failure pending");
    store.saved.settings.territory = store.saved.warningUid = 0;
    check(policy.sync(0, unknown, 19001, store) == Result::Idle, "territory removal discards pending write");
    store.saved.settings.territory = store.saved.warningUid = 12; store.fail = false;
    check(policy.sync(12, unknown, 25000, store) == Result::Idle && !store.saved.warning, "reselection cannot revive obsolete write");
    check(policy.sync(12, active, 25001, store) == Result::Saved && store.saved.warning, "fresh active writes immediately");
    store.fail = true;
    check(policy.sync(12, clear, 26000, store) == Result::Failed, "clear pending before new active");
    check(policy.sync(12, active, 26001, store) == Result::Idle, "new active cancels pending clear");
    store.fail = false;
    check(policy.sync(12, historical, 32000, store) == Result::Idle && store.saved.warning, "stale clear cannot remove newer warning");
    // Failed readback may have left a newer record even if RAM already equals the desired value.
    Store ambiguous; ambiguous.saved.settings.territory = ambiguous.saved.warningUid = 12;
    WarningPersistence repair;
    ambiguous.fail = true; ambiguous.uncertain = true;
    check(repair.sync(12, active, 0, ambiguous) == Result::Failed, "ambiguous write failure retained");
    check(repair.sync(12, clear, 1, ambiguous) == Result::Idle && repair.pending(), "superseding equal value must reconcile uncertain disk");
    check(repair.sync(12, unknown, 5000, ambiguous) == Result::Failed, "second failure backs off");
    check(repair.sync(12, unknown, 14999, ambiguous) == Result::Idle && ambiguous.attempts == 2, "second retry uses ten second backoff");
    ambiguous.fail = false;
    check(repair.sync(12, unknown, 15000, ambiguous) == Result::Saved && !ambiguous.uncertain && !ambiguous.saved.warning, "latest verified clear repairs uncertain disk");
    std::cout << checks << " warning persistence checks passed\n";
}
