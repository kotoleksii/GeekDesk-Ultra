#include "geekdesk/Runtime.h"
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <string>
using namespace geekdesk;
unsigned checks=0;
void check(bool b,const char* s){if(!b){std::cerr<<"FAIL: "<<s<<'\n';std::exit(1);}++checks;std::cout<<"PASS: "<<s<<'\n';}
bool calendar(uint64_t u,DisplayData& d){time_t t=static_cast<time_t>(u);tm l{};if(!localtime_r(&t,&l))return false;d.hour=l.tm_hour;d.minute=l.tm_min;d.day=l.tm_mday;d.month=l.tm_mon+1;d.weekday=(l.tm_wday+6)%7;return true;}
std::string alertBody(bool active=false){std::string body(27,'N');body[alertsInUaZaporizhzhiaUid]=active?'R':'N';return body;}
int main(){
    setenv("TZ","EET-2EEST,M3.5.0/3,M10.5.0/4",1);tzset();
    Runtime r;r.tick(0,true);check(!r.frame(calendar).display.timeValid,"cold boot time unknown");
    check(r.start(true,true).job==Job::None,"TLS requires time");
    check(r.synchronize(1795854060),"time anchor");
    check(r.frame(calendar).display.timeValid,"calendar composed");
    auto w=r.start(true,true);check(w.job==Job::Weather,"unconfigured alert never polled; weather starts directly");
    check(!r.configure(Settings()),"configuration blocked during active request");
    auto bad=w;bad.deadline++;check(!r.completeWeather(bad,true,WeatherSample()),"wrong deadline rejected");
    check(!r.completeWeather(w,false,WeatherSample()),"weather failure consumed");
    Settings s;s.territory=12;s.rotate=true;s.rotationSeconds=10;s.nightBrightness=0;
    Runtime noTokenRuntime;noTokenRuntime.tick(0,true);check(noTokenRuntime.synchronize(1795854060),"Alerts.in.ua clock anchor");
    check(noTokenRuntime.configure(s)&&noTokenRuntime.hasAlertRegion(),"verified Alerts.in.ua UID enables polling");
    auto noTokenWeather=noTokenRuntime.start(true,false);
    check(noTokenWeather.job==Job::Weather&&noTokenRuntime.frame(calendar).display.alert.state==State::Unknown,"missing token disables alerts without blocking weather");
    noTokenRuntime.completeWeather(noTokenWeather,false,WeatherSample());
    check(noTokenRuntime.restoreWarning(12),"configured territory restores historical warning");
    noTokenRuntime.tick(25000,true); // past the start-up splash
    auto historical=noTokenRuntime.frame(calendar);
    check(historical.display.alert.warning&&!historical.display.alert.current&&historical.display.alert.state==State::Unknown,"restored warning remains historical and unknown");
    check(historical.policy.screen==Screen::Warning,"historical warning keeps screen priority");
    check(noTokenRuntime.configure(s)&&noTokenRuntime.alertView().warning,"same Alerts.in.ua configuration preserves warning");
    check(noTokenRuntime.hasAlertRegion(),"restoring warning preserves configured monitoring");
    Settings disabled=s; disabled.territory=0;
    check(noTokenRuntime.configure(disabled)&&!noTokenRuntime.alertView().warning,"territory change removes old historical warning");
    check(r.configure(s),"Alerts.in.ua territory config accepted");
    r.tick(30000,true);auto a=r.start(true,true);check(a.job==Job::Alert,"alert takes priority");
    auto body=alertBody(true);AlertHttpResult meta{true,true,true,200,true,0};
    check(r.completeAlert(a,meta,body.data(),body.size()),"active confirmed");
    auto f=r.frame(calendar);check(f.policy.screen==Screen::Warning&&f.policy.brightness>=35,"warning overrides rotation and night");
    check(!r.completeAlert(a,meta,body.data(),body.size()),"replay ignored");
    r.tick(16000,false);f=r.frame(calendar);check(f.display.alert.warning&&!f.display.alert.current,"disconnect preserves historical warning");
    check(f.display.timeValid,"offline time remains valid");
    r.tick(30000,true);a=r.start(true,true);check(a.job==Job::Alert,"alert due on reconnect");
    auto clear=alertBody(false);r.tick(38000,true);check(!r.completeAlert(a,meta,clear.data(),clear.size()),"deadline cannot clear warning");
    check(r.frame(calendar).display.alert.warning,"late clear did not clear");
    r.tick(53000,true);a=r.start(true,true);check(a.job==Job::Alert,"retry scheduled");
    check(r.completeAlert(a,meta,clear.data(),clear.size()),"explicit fresh scoped state accepted");
    f=r.frame(calendar);check(!f.display.alert.warning&&f.display.alert.state==State::Clear,"returns to normal");
    s.territory=0;check(r.configure(s),"territory disabled");check(r.frame(calendar).display.alert.state==State::Unknown,"disabled is unknown not clear");
    s.territory=564;check(!r.configure(s),"unverified city rejected");
    Runtime reboot;reboot.tick(0,false);s.territory=12;check(reboot.configure(s)&&reboot.restoreWarning(12),"restore matching historical warning");
    f=reboot.frame(calendar);check(f.display.alert.warning&&!f.display.alert.current&&!f.display.timeValid,"historical warning without time");
    DisplayData d;check(calendar(1774745999,d)&&d.hour==2&&d.minute==59,"Kyiv before spring DST");
    check(calendar(1774746000,d)&&d.hour==4&&d.minute==0,"Kyiv spring DST skip");
    check(calendar(1792889999,d)&&d.hour==3&&d.minute==59,"Kyiv before autumn DST");
    check(calendar(1792890000,d)&&d.hour==3&&d.minute==0,"Kyiv autumn DST repeat");
    WeatherCache c;WeatherSample sample;sample.utc=1795854000;sample.dayStart=1795816800;sample.utcOffset=7200;sample.temperature=4;sample.feels=2;sample.low=1;sample.high=5;sample.sky=Condition::Cloudy;sample.count=1;sample.hours[0].utc=1795856400;sample.hours[0].sky=Condition::Cloudy;
    check(c.begin(1,9000)&&c.accept(1,10,1795854060,sample),"valid cache sample");
    check(c.view(11,1795854060,true,true).fresh,"weather initially fresh");c.disconnected();check(!c.view(12,1795854060,true,true).fresh,"quick reconnect cannot revive stale weather");
    Runtime integrated;integrated.tick(0,true);check(integrated.synchronize(1795854060),"integrated weather clock anchor");
    auto request=integrated.start(true,false);check(request.job==Job::Weather,"disabled alerts do not reserve scheduler; integrated weather request");
    check(integrated.completeWeather(request,true,sample),"verified weather flows through runtime");
    check(integrated.frame(calendar).weather.fresh,"frame uses same weather cache");
    integrated.tick(1,false);integrated.tick(2,true);check(!integrated.frame(calendar).weather.fresh,"runtime reconnect marks weather stale");
    Settings rotated;rotated.rotate=true;rotated.rotationSeconds=10;check(integrated.configure(rotated),"rotation setting applies");
    integrated.tick(30000,true);check(integrated.frame(calendar).policy.screen==Screen::Weather,"rotation selects weather");
    rotated.latitude++;check(integrated.configure(rotated)&&!integrated.frame(calendar).weather.known,"location invalidates integrated cache");
    request=integrated.start(true,false);
    check(request.job==Job::Weather,"location change immediately requests weather");
    integrated.tick(10001,false);integrated.tick(10002,true);
    check(integrated.cancelled(),"runtime cancels weather across a fast reconnect");
    check(!integrated.completeWeather(request,true,sample),"pre-disconnect response cannot restore freshness");
    Runtime reconnect;reconnect.tick(0,true);reconnect.configure(s);reconnect.synchronize(1795854060);
    auto first=reconnect.start(true,true);
    check(first.job==Job::Alert&&reconnect.completeAlert(first,meta,body.data(),body.size()),"reconnect fixture confirms warning");
    reconnect.tick(1000,false);reconnect.tick(1001,true);
    check(reconnect.alertView().warning&&!reconnect.alertView().current,"reconnect keeps warning but invalidates freshness");
    reconnect.tick(5000,true);auto refresh=reconnect.start(true,true);
    check(refresh.job==Job::Alert,"healthy alert refresh expedited on reconnect");
    reconnect.tick(5001,false);reconnect.tick(5002,true);
    check(reconnect.cancelled()&&!reconnect.completeAlert(refresh,meta,clear.data(),clear.size()),"late clear after reconnect rejected");
    check(reconnect.alertView().warning&&!reconnect.alertView().current,"cancelled clear preserves warning");
    Settings faces;faces.face=Face::Analog;check(preferredFaceScreen(faces,false,0)==Screen::Analog,"fixed analog preference");faces.nightFace=Face::Modular;check(preferredFaceScreen(faces,true,0)==Screen::Modular,"night face overrides fixed selection");faces.rotate=true;faces.rotationSeconds=10;faces.rotationSet=1;check(preferredFaceScreen(faces,false,0)==Screen::Clock&&preferredFaceScreen(faces,false,10000)==Screen::Weather&&preferredFaceScreen(faces,false,20000)==Screen::Analog&&preferredFaceScreen(faces,false,30000)==Screen::Modular&&preferredFaceScreen(faces,false,40000)==Screen::Clock,"four face cycle");check(preferredFaceScreen(faces,true,20000)==Screen::Modular,"night override wins over rotation");faces.nightFace=Face::Follow;check(preferredFaceScreen(faces,true,20000)==Screen::Analog,"follow inherits rotation");faces.rotationSet=0;check(preferredFaceScreen(faces,false,20000)==Screen::Clock,"legacy pair unchanged");
    View activeAlert{State::Active,true,true,true,State::Active,ThreatLevel::Red};
    check(presentation(activeAlert,Screen::CollegeLogo,false,80,5).screen==Screen::Warning,"active alert preempts college logo");
    HomeViewScreenSchedule cards;
    check(cards.update(activeAlert,0)==Screen::Warning,"HomeView shows a new active warning immediately");
    check(cards.update(activeAlert,9999)==Screen::Warning&&cards.update(activeAlert,10000)==Screen::Clock,"full-screen warning lasts exactly ten seconds");
    View retainedAlert{State::Unknown,false,true,true,State::Active,ThreatLevel::Red};
    check(cards.update(retainedAlert,299999)==Screen::Clock&&cards.update(activeAlert,300000)==Screen::Weather,"fresh confirmation of the same retained warning does not reset HomeView rotation");
    check(cards.update(activeAlert,308000)==Screen::Clock&&cards.update(activeAlert,600000)==Screen::CollegeLogo,"HomeView shows the college logo in the second equal slot");
    check(cards.update(activeAlert,608000)==Screen::Clock&&cards.update(activeAlert,900000)==Screen::Warning,"HomeView repeats the full-screen warning in the third equal slot");
    View clearAlert{State::Clear,true,false,false,State::Clear,ThreatLevel::Unknown};
    check(cards.update(clearAlert,900001)==Screen::Clock&&cards.update(clearAlert,1200000)==Screen::Weather&&cards.update(clearAlert,1500000)==Screen::CollegeLogo,"cleared-warning cycle alternates weather and the logo");
    {
        // Boot with a warning restored from storage: Home first, no duplicate full-screen card.
        HomeViewScreenSchedule boot;
        View restored{State::Unknown,false,true,true,State::Active,ThreatLevel::Unknown};
        check(boot.update(restored,0)==Screen::Clock&&boot.update(restored,5000)==Screen::Clock,"restored warning starts on Home, not full screen");
        check(boot.update(activeAlert,9000)==Screen::Clock&&boot.update(activeAlert,30000)==Screen::Clock,"first fresh poll confirming the restored warning does not interrupt Home");
        check(boot.update(activeAlert,120000)==Screen::Weather&&boot.update(activeAlert,420000)==Screen::CollegeLogo&&boot.update(activeAlert,720000)==Screen::Warning,"restored warning keeps the normal equal-slot rotation");
        HomeViewScreenSchedule changedLevel;
        View yellow{State::Active,true,true,true,State::Active,ThreatLevel::Yellow};
        changedLevel.update(restored,0);changedLevel.update(yellow,1000);
        check(changedLevel.update(activeAlert,2000)==Screen::Warning,"a known level that changes still interrupts");
        HomeViewScreenSchedule differentState;
        differentState.update(restored,0);
        View preliminary{State::Preliminary,true,true,false,State::Preliminary,ThreatLevel::Yellow};
        check(differentState.update(preliminary,1000)==Screen::Warning,"a different confirmed state after boot interrupts");
        HomeViewScreenSchedule cleared;cleared.update(restored,0);
        check(cleared.update(clearAlert,1000)==Screen::Clock,"fresh clear after a restored warning returns to plain Home");
        check(cleared.update(activeAlert,2000)==Screen::Warning,"a new warning after that clear is shown full screen");
    }
    HomeViewScreenSchedule calm;
    check(calm.update(clearAlert,0)==Screen::Clock&&calm.update(clearAlert,119999)==Screen::Clock,"Home remains the default before the first card");
    check(calm.update(clearAlert,120000)==Screen::Weather&&calm.update(clearAlert,127999)==Screen::Weather&&calm.update(clearAlert,128000)==Screen::Clock,"weather card has a ten-second window");
    check(calm.update(clearAlert,420000)==Screen::CollegeLogo&&calm.update(clearAlert,427999)==Screen::CollegeLogo&&calm.update(clearAlert,428000)==Screen::Clock,"college logo alternates in the next equal slot");
    HomeViewScreenSchedule memorial;
    check(memorial.update(clearAlert,0)==Screen::Clock&&memorial.update(clearAlert,120000,true)==Screen::Silence&&memorial.update(clearAlert,179999,true)==Screen::Silence,"minute of silence takes the full screen during local 09:00 minute");
    check(memorial.update(clearAlert,180000,false)==Screen::Clock,"minute of silence ends when local minute changes");
    HomeViewScreenSchedule interruptedMemorial;
    check(interruptedMemorial.update(clearAlert,0)==Screen::Clock&&interruptedMemorial.update(activeAlert,60000,true)==Screen::Warning&&interruptedMemorial.update(activeAlert,69999,true)==Screen::Warning&&interruptedMemorial.update(activeAlert,70000,true)==Screen::Silence,"fresh warning interrupts and then returns to the silence screen");
    check(presentation(activeAlert,Screen::Clock,false,80,5,false,Screen::Silence).screen==Screen::Silence&&presentation(activeAlert,Screen::Clock,false,80,5,false,Screen::Silence).allowAlertOverride,"silence screen keeps the current alert capsule visible");
    tm nine{};nine.tm_year=126;nine.tm_mon=11;nine.tm_mday=20;nine.tm_hour=9;nine.tm_isdst=-1;const time_t nineUtc=mktime(&nine);
    Runtime atNine;atNine.tick(0,false);check(atNine.synchronize(uint64_t(nineUtc))&&atNine.frame(calendar).policy.screen==Screen::Silence,"runtime selects silence at Kyiv local 09:00");
    Runtime preferred;preferred.tick(0,false);preferred.tick(30000,false);faces.rotate=false;check(preferred.configure(faces)&&preferred.frame(calendar).policy.screen==Screen::Analog,"runtime uses fixed selected face without valid time");
    {// Optional cards and the minute of silence can be turned off; the alert card never can.
     CardSet noWeather;noWeather.weather=false;CardSet none;none.weather=none.college=false;View clearView{State::Clear,true,false,false};
     HomeViewScreenSchedule a;check(a.update(clearView,0,false,noWeather)==Screen::Clock&&a.update(clearView,120000,false,noWeather)==Screen::CollegeLogo,"turning the weather card off leaves the college card in the first slot");
     HomeViewScreenSchedule b;check(b.update(clearView,0,false,none)==Screen::Clock&&b.update(clearView,120000,false,none)==Screen::Clock&&b.update(clearView,420000,false,none)==Screen::Clock,"with every optional card off Home stays on screen");
     HomeViewScreenSchedule w;check(w.update(activeAlert,0,false,none)==Screen::Warning&&w.update(activeAlert,60000,false,none)==Screen::Clock&&w.update(activeAlert,300000,false,none)==Screen::Warning,"the alert card stays in the rotation when every optional card is off");
     Runtime quiet;Settings off;off.minuteOfSilence=false;quiet.tick(0,false);check(quiet.configure(off)&&quiet.synchronize(uint64_t(nineUtc))&&quiet.frame(calendar).policy.screen!=Screen::Silence,"minute of silence can be turned off");
     Settings s;check(cardsOf(s).weather&&!cardsOf(s).college&&s.minuteOfSilence,"weather and the minute of silence are on by default, the college card is off");}
    {// Boot splash in the runtime: first frame, alert override, timeout, and reduced motion.
     Runtime fresh;fresh.tick(0,false);auto first=fresh.frame(calendar);
     check(first.policy.screen==Screen::Boot&&first.bootLevel==0,"the first frame after power-on is the boot splash");
     Settings quiet;quiet.reduceMotion=true;Runtime reduced;reduced.tick(0,false);check(reduced.configure(quiet)&&reduced.frame(calendar).policy.screen==Screen::Boot,"reduced motion still shows the splash");
     Runtime late;late.tick(0,false);late.frame(calendar);late.tick(25000,false);check(late.frame(calendar).policy.screen!=Screen::Boot,"the splash gives way after 25 s without answers");
     Runtime warned;warned.tick(0,false);Settings territory;territory.territory=12;
     check(warned.configure(territory)&&warned.restoreWarning(12)&&warned.frame(calendar).policy.screen==Screen::Boot,"a standing warning does not skip the splash at power-on");
     warned.tick(25000,false);check(warned.frame(calendar).display.alert.warning&&warned.frame(calendar).policy.screen!=Screen::Boot,"after the splash a standing warning shows on Home");
     // A new alert that arrives under the splash gets its full ten seconds right after it, even when weather never answers.
     // `gap` is a frame blocked by a network request; the splash itself is never interrupted.
     auto alertUnderSplash=[&](bool restored,uint32_t gapFrom,uint32_t gapTo,uint32_t& firstFull,uint32_t& lastFull,bool& splashKept){
         Runtime boot;boot.tick(0,true);boot.configure(territory);if(restored)boot.restoreWarning(12);boot.synchronize(1795854060);boot.frame(calendar);
         const auto active=alertBody(true);AlertHttpResult fine{true,true,true,200,true,0};firstFull=lastFull=0;splashKept=true;
         for(uint32_t t=8000;t<=60000;t+=100){
             if(t>gapFrom&&t<gapTo)continue;
             boot.tick(t,true);const auto job=boot.start(true,true);
             if(job.job==Job::Alert)boot.completeAlert(job,fine,active.data(),active.size());
             else if(job.job==Job::Weather)boot.completeWeather(job,false,WeatherSample());
             const Screen shown=boot.frame(calendar).policy.screen;
             if(t<25000&&shown!=Screen::Boot)splashKept=false;
             if(shown==Screen::Warning){if(!firstFull)firstFull=t;lastFull=t;}
         }};
     uint32_t firstFull=0,lastFull=0;bool splashKept=false;
     alertUnderSplash(false,0,0,firstFull,lastFull,splashKept);
     check(splashKept&&firstFull==25000&&lastFull==34900,"a new alert under the splash opens full screen for ten seconds right after it");
     alertUnderSplash(false,14000,25300,firstFull,lastFull,splashKept);
     check(splashKept&&firstFull==25300&&lastFull==35200,"a blocked request across the end of the splash does not lose the full-screen alert");
     alertUnderSplash(true,0,0,firstFull,lastFull,splashKept);
     check(splashKept&&firstFull==0,"a restored warning confirmed under the splash still continues on Home");}
    std::cout<<checks<<" runtime checks passed\n";
}
