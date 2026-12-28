#pragma once
#include "ClockCore.h"
#include "AlertsInUa.h"
#include "SettingsCore.h"
#include "WeatherRenderer.h"
#include "BootSplash.h"
#include "Motion.h"
namespace geekdesk {
struct RuntimeFrame {
    DisplayData display;
    WeatherView weather;
    Presentation policy{Screen::Clock,80,false,false};
    uint8_t bootLevel=255; // intensity of the start-up mark
};
using LocalCalendar = bool (*)(uint64_t,DisplayData&);
// Single owner of request IDs, cached observations and screen selection.
class Runtime {
public:
    uint64_t tick(uint32_t raw,bool online) {
        now_=mono_.update(raw);
        if (!online && online_) {
            alerts_.disconnected(); weather_.disconnected(); scheduler_.disconnected();
        }
        if (online && !online_) scheduler_.reconnected(now_);
        online_=online; return now_;
    }
    bool synchronize(uint64_t utc) {return clock_.synchronize(utc,now_);}
    bool configure(const Settings& s) {
        if(!validSettings(s)||scheduler_.active().job!=Job::None)return false;
        if(s.territory!=settings_.territory) scheduler_.alertScopeChanged(now_);
        if(!alerts_.configure(s.territory))return false;
        if(s.latitude!=settings_.latitude||s.longitude!=settings_.longitude||std::strcmp(s.city,settings_.city)) { weather_.locationChanged(); scheduler_.weatherScopeChanged(now_); }
        settings_=s; return true;
    }
    const Settings& settings()const{return settings_;}
    bool restoreWarning(uint16_t uid){return alerts_.restoreWarning(uid);}
    Request start(bool tlsReady,bool tokenReady){
        auto job=scheduler_.start(now_,online_,tlsReady&&clock_.read(now_).valid,alerts_.hasRegion()&&tokenReady);
        if(job.job==Job::Alert){
            if(!alerts_.hasRegion()||!tokenReady){scheduler_.finish(job.id,now_,false);return {Job::None,0,0};}
            poll_=alerts_.begin(job,now_);
            if(!poll_.schedulerId){scheduler_.finish(job.id,now_,false);return {Job::None,0,0};}
        }else if(job.job==Job::Weather&&!weather_.begin(job.id,job.deadline)){
            scheduler_.finish(job.id,now_,false);return {Job::None,0,0};
        }
        return job;
    }
    bool cancelled()const{return scheduler_.shouldCancel(now_,online_);}
    uint64_t monotonicNow()const{return now_;}
    uint64_t alertDueIn()const{return scheduler_.alertDueIn(now_);}
    bool hasAlertRegion()const{return alerts_.hasRegion();}
    bool completeAlert(const Request& job,const AlertHttpResult& http,const char* body,size_t size){
        if(!matches(job,Job::Alert))return false;
        bool ok=false;
        if(cancelled())alerts_.fail(poll_);else ok=alerts_.complete(poll_,http,body,size,now_);
        poll_={};scheduler_.finish(job.id,now_,ok);return ok;
    }
    bool completeWeather(const Request& job,bool verifiedResponse,const WeatherSample& sample){
        if(!matches(job,Job::Weather))return false;
        const auto time=clock_.read(now_);bool ok=false;
        if(!verifiedResponse||cancelled()||!time.valid)weather_.fail(job.id);
        else ok=weather_.accept(job.id,now_,time.utcSeconds,sample);
        scheduler_.finish(job.id,now_,ok);return ok;
    }
    ClockReading time()const{return clock_.read(now_);}
    View alertView(){return alerts_.view(now_);}
    bool busy()const{return scheduler_.active().job!=Job::None;}
    RuntimeFrame frame(LocalCalendar calendar){
        RuntimeFrame f;const auto t=time();
        f.display.timeValid=t.valid&&calendar&&calendar(t.utcSeconds,f.display);
        f.display.alert=alerts_.view(now_);
        std::snprintf(f.display.territory,sizeof(f.display.territory),"%s",settings_.territory==12?"Запорізька область":"Територію не обрано");
        f.weather=weather_.view(now_,t.utcSeconds,online_,t.valid);
        const bool night=nightAt(settings_,f.display.timeValid,uint16_t(f.display.hour*60+f.display.minute));
        const auto preferred=preferredFaceScreen(settings_,night,now_);
        const bool minuteOfSilence=settings_.minuteOfSilence&&f.display.timeValid&&f.display.hour==9&&f.display.minute==0;
        if(splash_.active())homeViewSchedule_.holdWarning(now_);
        const Screen scheduled=homeViewSchedule_.update(f.display.alert,now_,minuteOfSilence,cardsOf(settings_));
        f.policy=presentation(f.display.alert,preferred,night,settings_.dayBrightness,settings_.nightBrightness,
                              scheduled==Screen::Warning,scheduled);
        BootProgress progress;progress.wifi=online_;progress.time=t.valid;progress.alerts=f.display.alert.current;progress.weather=f.weather.known;
        if(minuteOfSilence)splash_.skip();
        if(splash_.update(now_,progress)){
            const uint8_t brightness=night?settings_.nightBrightness:settings_.dayBrightness;
            f.policy={Screen::Boot,brightness,night,false};
            f.bootLevel=motion::bootLevel(uint32_t(now_),!settings_.reduceMotion);
        }
        return f;
    }
private:
    bool matches(const Request& r,Job j)const{auto a=scheduler_.active();return r.job==j&&a.job==j&&r.id&&r.id==a.id&&r.deadline==a.deadline;}
    MonotonicClock mono_;ClockCore clock_;NetworkScheduler scheduler_;AlertService alerts_;WeatherCache weather_;Settings settings_;AlertPoll poll_{};HomeViewScreenSchedule homeViewSchedule_;BootSplash splash_;uint64_t now_=0;bool online_=false;
};
}
