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
constexpr uint64_t homeViewFirstCardAtMs=60000ULL;
constexpr uint64_t homeViewCardDurationMs=10000ULL;
constexpr uint64_t homeViewSlotPeriodMs=200000ULL;
constexpr uint8_t warningHomeBrightnessFloor=20;
inline bool collegeLogoDue(uint64_t now){return now>=collegeLogoFirstAtMs&&((now-collegeLogoFirstAtMs)%collegeLogoPeriodMs)<collegeLogoDurationMs;}
inline Screen preferredFaceScreen(const Settings& s,bool night,uint64_t now){
    if(night&&s.nightFace!=Face::Follow)return faceScreen(s.nightFace);
    if(!s.rotate||!s.rotationSeconds)return faceScreen(s.face);
    const uint8_t count=s.rotationSet==1?4:2;
    return faceScreen(static_cast<Face>((now/(uint64_t(s.rotationSeconds)*1000))%count));
}
inline Screen selectedScreen(const Settings& s,bool night,uint64_t now){
    return collegeLogoDue(now)?Screen::CollegeLogo:preferredFaceScreen(s,night,now);
}
inline Screen normalScreen(Screen s){return s==Screen::Weather||s==Screen::Analog||s==Screen::Modular||s==Screen::CollegeLogo?s:Screen::Clock;}
struct Presentation { Screen screen; uint8_t brightness; bool nightTint; bool allowAlertOverride; };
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
// Full-screen cards use equal slots; Home is the default between them.
class HomeViewScreenSchedule {
public:
    Screen update(const View& alert,uint64_t now){
        const bool changed=alert.warning&&(!warningSeen_||
            (alert.current&&(!lastCurrent_||alert.state!=lastState_||alert.level!=lastLevel_)));
        if(changed){
            warningSeen_=true;lastCurrent_=alert.current;lastState_=alert.state;lastLevel_=alert.level;
            initialized_=true;nextSlotAt_=now+homeViewSlotPeriodMs;nextSlot_=0;
            activeScreen_=Screen::Warning;activeUntil_=now+homeViewCardDurationMs;
            return activeScreen_;
        }
        if(!alert.warning){
            warningSeen_=false;lastCurrent_=false;
            if(activeScreen_==Screen::Warning){activeScreen_=Screen::Clock;activeUntil_=0;}
        }else{
            lastCurrent_=alert.current;lastState_=alert.state;lastLevel_=alert.level;
        }
        if(!initialized_){initialized_=true;nextSlotAt_=now+homeViewFirstCardAtMs;nextSlot_=0;}
        if(now>=nextSlotAt_){
            const Screen withAlert[3]={Screen::Weather,Screen::CollegeLogo,Screen::Warning};
            const Screen withoutAlert[2]={Screen::Weather,Screen::CollegeLogo};
            const uint8_t count=alert.warning?3:2;
            const uint64_t missed=(now-nextSlotAt_)/homeViewSlotPeriodMs;
            nextSlot_=uint8_t((nextSlot_%count+missed%count)%count);
            nextSlotAt_+=(missed+1)*homeViewSlotPeriodMs;
            const Screen target=alert.warning?withAlert[nextSlot_]:withoutAlert[nextSlot_];
            nextSlot_=uint8_t((nextSlot_+1)%count);
            activeScreen_=target;activeUntil_=now+homeViewCardDurationMs;
        }
        return now<activeUntil_?activeScreen_:Screen::Clock;
    }
private:
    uint64_t nextSlotAt_=0,activeUntil_=0;
    State lastState_=State::Unknown;
    ThreatLevel lastLevel_=ThreatLevel::Unknown;
    Screen activeScreen_=Screen::Clock;
    uint8_t nextSlot_=0;
    bool initialized_=false,warningSeen_=false,lastCurrent_=false;
};
inline Presentation presentation(const View& alert, Screen preferred, bool night,
                                uint8_t dayBrightness, uint8_t nightBrightness,
                                bool showWarningScreen=true,Screen scheduled=Screen::Clock) {
    if (alert.warning && showWarningScreen) {
        const uint8_t requested = night ? nightBrightness : dayBrightness;
        return {Screen::Warning, static_cast<uint8_t>(requested < 35 ? 35 : requested), false, false};
    }
    if(alert.warning){
        const uint8_t requested=night?nightBrightness:dayBrightness;
        if(scheduled==Screen::Weather||scheduled==Screen::CollegeLogo)
            return {scheduled,static_cast<uint8_t>(requested<35?35:requested),night,true};
        return {Screen::Clock,static_cast<uint8_t>(requested<warningHomeBrightnessFloor?warningHomeBrightnessFloor:requested),night,false};
    }
    if(scheduled==Screen::Weather||scheduled==Screen::CollegeLogo)
        return {scheduled,night?nightBrightness:dayBrightness,night,false};
    return {normalScreen(preferred),
            night ? nightBrightness : dayBrightness, night,false};
}
} // namespace geekdesk
