#include "geekdesk/ClockCore.h"
#include "geekdesk/NetworkScheduler.h"
#include "geekdesk/DisplayPolicy.h"
#include <cstdlib>
#include <iostream>
using namespace geekdesk;
static unsigned count = 0;
void check(bool ok, const char* label) {
    if (!ok) { std::cerr << "FAIL: " << label << '\n'; std::exit(1); }
    ++count; std::cout << "PASS: " << label << '\n';
}
int main() {
    MonotonicClock m;
    check(m.update(0xfffffff0U) == 0, "monotonic starts at zero");
    check(m.update(0xffffffffU) == 15, "before wrap");
    check(m.update(0) == 16, "millis wraps");
    check(m.update(100) == 116, "after wrap");
    check(m.update(0xffffffffU) == 4294967311ULL, "long elapsed uses 64 bits");
    check(m.update(0) == 4294967312ULL, "second wrap");
    ClockCore clock;
    check(!clock.read(0).valid, "cold boot has no time");
    check(!clock.synchronize(0, 0), "reject implausible epoch");
    check(clock.synchronize(1795854060, 123), "valid time anchor");
    check(clock.read(1123).utcSeconds == 1795854061, "offline clock advances");
    check(clock.read(3600123).utcSeconds == 1795857660, "offline one hour");
    check(!clock.read(122).valid, "reject backwards monotonic reading");
    check(!clock.synchronize(1795854060, 122), "reject stale anchor");
    check(clock.synchronize(1795854059, 200), "allow NTP correction backwards");
    check(clock.read(200).utcSeconds == 1795854059, "corrected wall time");
    ClockCore reboot;
    check(!reboot.read(10000).valid, "new boot does not restore false time");
    NetworkScheduler n;
    check(n.start(0, false, true).job == Job::None, "offline no request");
    check(n.start(0, true, false).job == Job::None, "no TLS before time ready");
    auto a = n.start(0, true, true);
    check(a.job == Job::Alert && a.deadline == 8000, "alerts first");
    check(n.start(1, true, true).job == Job::None, "single flight");
    check(!n.finish(a.id + 1, 10, true), "foreign completion rejected");
    check(n.finish(a.id, 100, true), "close alert request");
    check(n.alertDueIn(100) == 15000, "alert due window starts after successful poll");
    check(n.alertDueIn(15099) == 1 && n.alertDueIn(15100) == 0, "alert due window reaches zero");
    auto w = n.start(100, true, true);
    check(w.job == Job::Weather, "weather fits before next alert");
    check(!n.shouldCancel(10099, true), "weather within budget");
    check(n.shouldCancel(10100, true), "weather cancellation at deadline");
    check(n.start(15100, true, true).job == Job::None, "deadline does not release live socket");
    check(n.finish(w.id, 15100, true), "late response releases transport only");
    a = n.start(15100, true, true);
    check(a.job == Job::Alert, "overdue alert after close");
    check(n.shouldCancel(15101, false), "disconnect requests cancel");
    check(n.finish(a.id, 15101, false), "alert failure closes");
    check(n.start(30100, true, true).job == Job::None, "backoff before due");
    a = n.start(30101, true, true);
    check(a.job == Job::Alert, "alert retry wins over weather");
    check(n.finish(a.id, 30102, false), "second alert failure");
    w = n.start(30102, true, true);
    check(w.job == Job::Weather, "weather during alert backoff");
    check(n.finish(w.id, 30103, true), "weather completed");
    check(n.start(60101, true, true).job == Job::None, "second backoff doubled");
    check(n.start(60102, true, true).job == Job::Alert, "retry after second backoff");
    NetworkScheduler near;
    a = near.start(0,true,true); near.finish(a.id,100,true);
    check(near.start(5101,true,true).job == Job::None, "reserve alert window");
    check(near.start(15100,true,true).job == Job::Alert, "alert starts when due");
    NetworkScheduler disabled;
    w=disabled.start(0,true,true,false);
    check(w.job==Job::Weather,"disabled alert never creates phantom request");
    check(disabled.finish(w.id,100,true),"weather completes with alerts disabled");
    check(disabled.start(101,true,true,false).job==Job::None,"disabled alert leaves weather cadence alone");
    check(disabled.start(101,true,true,true).job==Job::Alert,"enabled alert takes priority immediately");
    NetworkScheduler link;
    a=link.start(0,true,true);link.disconnected();link.reconnected(20);
    check(link.shouldCancel(20,true),"disconnect remains latched after reconnect");
    check(link.start(20,true,true).job==Job::None,"reconnect cannot release active transport");
    check(link.finish(a.id,21,true),"cancelled transport can close");
    check(link.alertDueIn(21)==15000,"cancelled success treated as failure");
    link.reconnected(100);
    check(link.alertDueIn(100)==14921,"reconnect preserves failure backoff");
    a=link.start(15021,true,true);check(a.job==Job::Alert,"failed alert retried at due time");
    link.finish(a.id,15022,true);
    link.reconnected(15023);
    check(link.alertDueIn(15023)==4999,"healthy reconnect refreshes with cooldown");
    link.reconnected(15024);
    check(link.alertDueIn(15024)==4998,"repeated reconnect cannot push due time back");
    a=link.start(20022,true,true);check(a.job==Job::Alert,"alert refresh after cooldown");
    link.finish(a.id,20023,true);
    w=link.start(20023,true,true);check(w.job==Job::Weather,"weather fits after refreshed alert");
    link.finish(w.id,20024,true);link.reconnected(30000);
    check(link.start(30000,true,true).job==Job::Alert,"reconnect refresh prioritizes alert over stale weather");
    auto retry=link.active();link.finish(retry.id,30001,true);
    w=link.start(30001,true,true);check(w.job==Job::Weather,"weather refreshed without waiting fifteen minutes");
    link.finish(w.id,30002,false);link.reconnected(30003);
    check(link.start(30003,true,true,false).job==Job::None,"weather failure backoff survives reconnect");
    link.weatherScopeChanged(30004);
    check(link.start(30004,true,true,false).job==Job::Weather,"location change invalidates old weather backoff");
    AlertState state;
    auto p = presentation(state.view(0), Screen::Clock, true, 80, 5);
    check(p.screen == Screen::Clock && p.nightTint && p.brightness == 5, "night standby");
    state.accept(state.beginRequest(),Observation::Active,1);
    p = presentation(state.view(1), Screen::Weather, true, 80, 0);
    check(p.screen == Screen::Warning && !p.nightTint && p.brightness == 35, "alert overrides zero brightness");
    state.disconnected();
    check(presentation(state.view(2),Screen::Weather,true,80,5).screen == Screen::Warning, "stale active still overrides");
    state.accept(state.beginRequest(),Observation::Clear,3);
    check(presentation(state.view(3),Screen::Weather,false,80,5).screen == Screen::Weather, "confirmed clear restores selected view");
    std::cout << count << " core checks passed\n";
}
