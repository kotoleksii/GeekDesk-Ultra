#include "geekdesk/AlertState.h"
#include <cstdlib>
#include <iostream>
using namespace geekdesk;
static unsigned count = 0;
void check(bool ok, const char* label) {
    if (!ok) { std::cerr << "FAIL: " << label << '\n'; std::exit(1); }
    ++count; std::cout << "PASS: " << label << '\n';
}
int main() {
    AlertState a(60000);
    check(a.view(0).state == State::Unknown, "cold boot unknown");
    check(a.accept(a.beginRequest(), Observation::Clear, 1), "accept clear");
    check(a.view(1).state == State::Clear && !a.view(1).warning, "fresh clear");
    check(a.view(60001).state == State::Unknown, "clear expires at TTL");
    check(a.accept(a.beginRequest(), Observation::Active, 60002), "accept active");
    check(a.view(60002).warning && a.view(60002).current, "active takes priority");
    check(a.fail(a.beginRequest()), "transport failure accepted");
    check(a.view(60003).state == State::Unknown && a.view(60003).warning, "failure never clears active warning");
    check(a.accept(a.beginRequest(), Observation::Partial, 60004), "partial scope accepted");
    check(a.view(60004).state == State::Partial && a.view(60004).previouslyActive, "partial cannot clear prior active");
    check(a.accept(a.beginRequest(), Observation::Preliminary, 60005), "preliminary accepted");
    check(a.view(60005).warning && a.view(60005).previouslyActive, "preliminary cannot clear prior active");
    check(a.accept(a.beginRequest(), Observation::Clear, 60006), "explicit clear accepted");
    check(!a.view(60006).warning && a.view(60006).state == State::Clear, "only confirmed clear releases warning");
    auto old = a.beginRequest(); auto next = a.beginRequest();
    check(!a.accept(old, Observation::Clear, 60007), "superseded response rejected");
    check(a.accept(next, Observation::Active, 60008), "latest response accepted");
    check(!a.accept(next, Observation::Clear, 60009), "duplicate response rejected");
    check(a.view(120008).warning && !a.view(120008).current, "active expiry retains warning");
    check(!a.view(4294967296ULL + 120008).current, "long uptime cannot resurrect data");
    auto pending = a.beginRequest(); a.disconnected();
    check(!a.accept(pending, Observation::Clear, 120009), "disconnect invalidates in-flight response");
    pending = a.beginRequest(); a.resetTerritory();
    check(!a.accept(pending, Observation::Active, 120010), "old territory response rejected");
    check(a.view(120010).state == State::Unknown && !a.view(120010).warning, "new territory starts unknown");
    a.restoreWarning();
    check(a.view(0).warning && !a.view(0).current, "persisted active survives reboot as stale warning");
    check(a.accept(a.beginRequest(), Observation::Unknown, 1), "invalid observation handled");
    check(a.view(1).warning && !a.view(1).current, "invalid observation preserves warning");
    check(a.accept(a.beginRequest(), Observation::Clear, 10), "clear after restored warning");
    check(!a.view(9).current, "backwards monotonic time invalidates freshness");
    a.resetTerritory();
    check(a.accept(a.beginRequest(), Observation::Active, 20, ThreatLevel::Yellow), "explicit yellow level");
    check(a.view(20).level == ThreatLevel::Yellow && a.view(20).warning, "yellow active independent of scope");
    check(a.accept(a.beginRequest(), Observation::Active, 21, ThreatLevel::Red) && a.view(21).level == ThreatLevel::Red, "yellow to red without clear");
    check(a.accept(a.beginRequest(), Observation::Active, 22, ThreatLevel::Yellow) && a.view(22).level == ThreatLevel::Yellow, "red to yellow remains active");
    check(a.view(60022).level == ThreatLevel::Yellow && !a.view(60022).current && a.view(60022).warning, "stale level retained as history");
    check(a.accept(a.beginRequest(), Observation::Partial, 60023, ThreatLevel::Yellow) && a.view(60023).level == ThreatLevel::Unknown && a.view(60023).warning, "child level cannot relabel retained whole warning");
    check(a.accept(a.beginRequest(), Observation::Clear, 60024, ThreatLevel::Red) && a.view(60024).level == ThreatLevel::Unknown && !a.view(60024).warning, "clear erases severity");
    check(a.accept(a.beginRequest(), Observation::Partial, 60025, ThreatLevel::Yellow) && a.view(60025).state == State::Partial && a.view(60025).level == ThreatLevel::Yellow, "child scope and level independent");
    a.resetTerritory();check(a.view(60026).level == ThreatLevel::Unknown,"territory reset erases severity");
    check(a.accept(a.beginRequest(),Observation::Preliminary,60027,ThreatLevel::Yellow)&&a.view(60027).state==State::Preliminary&&a.view(60027).level==ThreatLevel::Yellow,"yellow preliminary state retains provider level");
    std::cout << count << " checks passed\n";
}
