#pragma once
#include "DisplayRenderer.h"

namespace geekdesk {
// A quiet, static observance card; the active warning remains visible when present.
class SilenceRenderer {
public:
    explicit SilenceRenderer(DisplayRenderer& renderer):r_(renderer){}
    void invalidate(){valid_=false;}

    void render(const DisplayData& data,bool night,bool allowAlertOverride=false){
        if(data.alert.warning&&!allowAlertOverride){
            if(valid_)r_.invalidate();
            r_.render(data,night);
            valid_=false;
            return;
        }
        if(valid_&&night_==night&&sameAlert(data.alert,lastAlert_)&&
           data.timeValid==lastTimeValid_&&data.hour==lastHour_&&data.minute==lastMinute_)return;

        night_=night;
        r_.backgroundColor_=night?display::collegeNightNavy:display::collegeNavy;
        r_.invalidate();
        r_.s_.fill(0,0,display::width,display::height,r_.backgroundColor_);
        const Pixel fg=display::text(night),muted=display::secondary(night);
        r_.collegeLogoMark((display::width-display::silenceLogoSide)/2,display::silenceLogoY,
                           display::silenceLogoSide,night?display::collegeNightGold:display::collegeGold,
                           r_.backgroundColor_);
        char time[8];
        if(data.timeValid&&data.hour<24&&data.minute<60)
            std::snprintf(time,sizeof(time),"%02u:%02u",unsigned(data.hour),unsigned(data.minute));
        else
            std::snprintf(time,sizeof(time),"09:00");
        r_.centered(time,DisplayRenderer::large(),display::silenceTimeBaseline,fg,sizeof(time),
                    display::center,display::width);
        r_.s_.fill(105,display::silenceDividerY,30,1,night?display::collegeNightGold:display::collegeGold);
        r_.centered("Хвилина",DisplayRenderer::medium(),display::silenceFirstBaseline,muted);
        r_.centered("мовчання",DisplayRenderer::medium(),display::silenceSecondBaseline,muted);

        if(data.alert.warning){
            const Pixel accent=DisplayRenderer::alertAccent(data.alert);
            r_.capsule(display::silenceAlertPillX,display::silenceAlertPillY,
                       display::silenceAlertPillWidth,display::silenceAlertPillHeight,
                       DisplayRenderer::alertBackground(data.alert,night));
            r_.warningIconAt(40,display::silenceAlertPillY+display::silenceAlertPillHeight/2,
                             14,accent,data.alert.current?data.alert.level:ThreatLevel::Unknown);
            r_.centered(DisplayRenderer::alertLabel(data.alert),DisplayRenderer::small(),230,accent,48,
                        display::silenceAlertTextCenterX,display::silenceAlertTextWidth);
        }

        lastAlert_=data.alert;lastTimeValid_=data.timeValid;lastHour_=data.hour;lastMinute_=data.minute;
        valid_=true;
    }

private:
    DisplayRenderer& r_;
    bool valid_=false,night_=false,lastTimeValid_=false;
    uint8_t lastHour_=0,lastMinute_=0;
    View lastAlert_{State::Unknown,false,false,false};

    static bool sameAlert(const View& a,const View& b){
        return a.state==b.state&&a.current==b.current&&a.warning==b.warning&&
               a.previouslyActive==b.previouslyActive&&a.lastKnown==b.lastKnown&&a.level==b.level;
    }
};
} // namespace geekdesk
