#pragma once
#include "AlertState.h"
#include "SettingsCore.h"
namespace geekdesk {
enum class Screen : uint8_t { Clock, Weather, Warning, Analog, Modular, CollegeLogo, Silence, Boot };
inline Screen faceScreen(Face f){switch(f){case Face::Weather:return Screen::Weather;case Face::Analog:return Screen::Analog;case Face::Modular:return Screen::Modular;default:return Screen::Clock;}}
constexpr uint64_t homeViewFirstCardAtMs=120000ULL;
constexpr uint64_t homeViewCardDurationMs=8000ULL,homeViewAlertChangeMs=10000ULL;
constexpr uint64_t homeViewSlotPeriodMs=300000ULL;
constexpr uint8_t warningHomeBrightnessFloor=20;
inline Screen preferredFaceScreen(const Settings& s,bool night,uint64_t now){
    if(night&&s.nightFace!=Face::Follow)return faceScreen(s.nightFace);
    if(!s.rotate||!s.rotationSeconds)return faceScreen(s.face);
    const uint8_t count=s.rotationSet==1?4:2;
    return faceScreen(static_cast<Face>((now/(uint64_t(s.rotationSeconds)*1000))%count));
}
inline Screen normalScreen(Screen s){return s==Screen::Weather||s==Screen::Analog||s==Screen::Modular||s==Screen::CollegeLogo||s==Screen::Silence||s==Screen::Boot?s:Screen::Clock;}
struct Presentation { Screen screen; uint8_t brightness; bool nightTint; bool allowAlertOverride; };
// Which optional cards join the rotation. The alert card is not optional: it appears whenever a warning is active.
struct CardSet { bool weather=true, college=true; };
inline CardSet cardsOf(const Settings& s){CardSet c;c.weather=s.weatherCard;c.college=s.collegeCard;return c;}
// Full-screen cards use equal slots; Home is the default between them.
class HomeViewScreenSchedule {
public:
    Screen update(const View& alert,uint64_t now,bool minuteOfSilence=false,const CardSet& cards=CardSet()){
        const State observedState=alert.current?alert.state:alert.lastKnown;
        // A warning restored from storage at boot is historical: Home carries its status capsule until the
        // first fresh poll, and that poll confirming the same state only fills in the level.
        if(alert.warning&&!warningSeen_&&!alert.current&&!initialized_){
            warningSeen_=true;lastState_=observedState;lastLevel_=alert.level;
        }
        const bool levelChanged=alert.level!=lastLevel_&&lastLevel_!=ThreatLevel::Unknown;
        const bool changed=alert.warning&&(!warningSeen_||
            (alert.current&&(observedState!=lastState_||levelChanged)));
        if(changed){
            warningSeen_=true;lastState_=observedState;lastLevel_=alert.level;
            initialized_=true;nextSlotAt_=now+homeViewSlotPeriodMs;nextSlot_=0;
            activeScreen_=Screen::Warning;activeUntil_=now+homeViewAlertChangeMs;
            return activeScreen_;
        }
        if(!alert.warning){
            warningSeen_=false;
            if(activeScreen_==Screen::Warning){activeScreen_=Screen::Clock;activeUntil_=0;}
        }else if(alert.current){
            lastState_=observedState;lastLevel_=alert.level;
        }
        if(!initialized_){initialized_=true;nextSlotAt_=now+homeViewFirstCardAtMs;nextSlot_=0;}
        if(now>=nextSlotAt_){
            Screen rotation[3];
            const uint8_t count=rotationCards(alert,cards,rotation);
            const uint64_t missed=(now-nextSlotAt_)/homeViewSlotPeriodMs;
            nextSlotAt_+=(missed+1)*homeViewSlotPeriodMs;
            if(count){
                nextSlot_=uint8_t((nextSlot_%count+missed%count)%count);
                const Screen target=rotation[nextSlot_];
                nextSlot_=uint8_t((nextSlot_+1)%count);
                activeScreen_=target;activeUntil_=now+homeViewCardDurationMs;
            }
        }
        // A scheduled full warning interrupts the observance; the silence card resumes after it.
        if(activeScreen_==Screen::Warning&&now<activeUntil_)return activeScreen_;
        if(minuteOfSilence)return Screen::Silence;
        return now<activeUntil_?activeScreen_:Screen::Clock;
    }
    // The boot splash covers the screen: a full-screen warning keeps its whole slot until somebody can see it.
    void holdWarning(uint64_t now){if(activeScreen_==Screen::Warning)activeUntil_=now+homeViewAlertChangeMs;}
private:
    static uint8_t rotationCards(const View& alert,const CardSet& cards,Screen (&out)[3]){
        uint8_t n=0;
        if(cards.weather)out[n++]=Screen::Weather;
        if(cards.college)out[n++]=Screen::CollegeLogo;
        if(alert.warning)out[n++]=Screen::Warning;
        return n;
    }
    uint64_t nextSlotAt_=0,activeUntil_=0;
    State lastState_=State::Unknown;
    ThreatLevel lastLevel_=ThreatLevel::Unknown;
    Screen activeScreen_=Screen::Clock;
    uint8_t nextSlot_=0;
    bool initialized_=false,warningSeen_=false;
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
        if(scheduled==Screen::Silence)
            return {Screen::Silence,static_cast<uint8_t>(requested<35?35:requested),night,true};
        if(scheduled==Screen::Weather||scheduled==Screen::CollegeLogo)
            return {scheduled,static_cast<uint8_t>(requested<35?35:requested),night,true};
        return {Screen::Clock,static_cast<uint8_t>(requested<warningHomeBrightnessFloor?warningHomeBrightnessFloor:requested),night,false};
    }
    if(scheduled==Screen::Silence)return {Screen::Silence,night?nightBrightness:dayBrightness,night,false};
    if(scheduled==Screen::Weather||scheduled==Screen::CollegeLogo)
        return {scheduled,night?nightBrightness:dayBrightness,night,false};
    return {normalScreen(preferred),
            night ? nightBrightness : dayBrightness, night,false};
}
} // namespace geekdesk
