#pragma once
#include "AlertState.h"
#include "SettingsCore.h"
namespace geekdesk {
enum class Screen : uint8_t { Clock, Weather, Warning, Analog, Modular, CollegeLogo };
inline Screen faceScreen(Face f){switch(f){case Face::Weather:return Screen::Weather;case Face::Analog:return Screen::Analog;case Face::Modular:return Screen::Modular;default:return Screen::Clock;}}
constexpr uint64_t collegeLogoFirstAtMs=60000ULL;
constexpr uint64_t collegeLogoPeriodMs=1800000ULL;
constexpr uint64_t collegeLogoDurationMs=8000ULL;
constexpr uint64_t warningScreenDurationMs=10000ULL;
constexpr uint64_t warningScreenReminderPeriodMs=600000ULL;
constexpr uint8_t warningHomeBrightnessFloor=20;
inline bool collegeLogoDue(uint64_t now){return now>=collegeLogoFirstAtMs&&((now-collegeLogoFirstAtMs)%collegeLogoPeriodMs)<collegeLogoDurationMs;}
inline Screen selectedScreen(const Settings& s,bool night,uint64_t now){
    if(collegeLogoDue(now))return Screen::CollegeLogo;
    if(night&&s.nightFace!=Face::Follow)return faceScreen(s.nightFace);
    if(!s.rotate||!s.rotationSeconds)return faceScreen(s.face);
    const uint8_t count=s.rotationSet==1?4:2;
    return faceScreen(static_cast<Face>((now/(uint64_t(s.rotationSeconds)*1000))%count));
}
inline Screen normalScreen(Screen s){return s==Screen::Weather||s==Screen::Analog||s==Screen::Modular||s==Screen::CollegeLogo?s:Screen::Clock;}
struct Presentation { Screen screen; uint8_t brightness; bool nightTint; };
class WarningScreenSchedule {
public:
    bool update(const View& alert,uint64_t now){
        if(!alert.warning){active_=false;lastCurrent_=false;return false;}
        const bool newObservation=!active_||(alert.current&&(!lastCurrent_||alert.state!=lastState_||alert.level!=lastLevel_));
        if(newObservation){
            active_=true;fullUntil_=now+warningScreenDurationMs;nextReminder_=now+warningScreenReminderPeriodMs;
        }else if(now>=nextReminder_&&now>=fullUntil_){
            fullUntil_=now+warningScreenDurationMs;nextReminder_=now+warningScreenReminderPeriodMs;
        }
        lastCurrent_=alert.current;lastState_=alert.state;lastLevel_=alert.level;
        return now<fullUntil_;
    }
private:
    uint64_t fullUntil_=0,nextReminder_=0;
    State lastState_=State::Unknown;
    ThreatLevel lastLevel_=ThreatLevel::Unknown;
    bool active_=false,lastCurrent_=false;
};
inline Presentation presentation(const View& alert, Screen preferred, bool night,
                                uint8_t dayBrightness, uint8_t nightBrightness,
                                bool showWarningScreen=true) {
    if (alert.warning && showWarningScreen) {
        const uint8_t requested = night ? nightBrightness : dayBrightness;
        return {Screen::Warning, static_cast<uint8_t>(requested < 35 ? 35 : requested), false};
    }
    if(alert.warning){
        const uint8_t requested=night?nightBrightness:dayBrightness;
        return {Screen::Clock,static_cast<uint8_t>(requested<warningHomeBrightnessFloor?warningHomeBrightnessFloor:requested),night};
    }
    return {normalScreen(preferred),
            night ? nightBrightness : dayBrightness, night};
}
} // namespace geekdesk
