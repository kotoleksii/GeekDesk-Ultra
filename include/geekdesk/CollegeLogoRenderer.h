#pragma once
#include "DisplayRenderer.h"

namespace geekdesk {
class CollegeLogoRenderer {
public:
    explicit CollegeLogoRenderer(DisplayRenderer& renderer):r_(renderer){}
    void invalidate(){valid_=false;}

    void render(const DisplayData& data,bool night,bool allowAlertOverride=false){
        if(data.alert.warning&&!allowAlertOverride){
            if(valid_)r_.invalidate();
            r_.render(data,false);
            valid_=false;
            return;
        }
        const bool alertChanged=data.alert.warning!=lastWarning_||
            (data.alert.warning&&(data.alert.current!=lastCurrent_||data.alert.state!=lastState_||
             data.alert.lastKnown!=lastKnown_||data.alert.previouslyActive!=lastPreviouslyActive_||data.alert.level!=lastLevel_));
        if(valid_&&night_==night&&!alertChanged)return;
        night_=night;
        const Pixel bg=night?display::collegeNightNavy:display::collegeNavy;
        const Pixel mark=night?display::collegeNightGold:display::collegeGold;
        const Pixel copy=night?display::collegeNightCopy:display::collegeCopy;
        r_.background_=&CollegeLogoRenderer::background;
        r_.backgroundContext_=this;
        r_.s_.fill(0,0,display::width,display::height,bg);
        const int side=display::collegeLogoCanvasSide;
        r_.collegeLogoMark((display::width-side)/2,12,side,mark,bg);
        const int firstLine=data.alert.warning?181:190;
        r_.centered("ЗАПОРІЗЬКИЙ",r_.small(),firstLine,copy);
        r_.centered("ЕЛЕКТРОТЕХНІЧНИЙ",r_.small(),firstLine+17,copy);
        r_.centered("ФАХОВИЙ КОЛЕДЖ",r_.small(),firstLine+34,copy);
        if(data.alert.warning){
            r_.capsule(display::collegeAlertPillX,display::collegeAlertPillY,display::collegeAlertPillWidth,
                       display::collegeAlertPillHeight,DisplayRenderer::alertBackground(data.alert,night));
            r_.centered(DisplayRenderer::alertLabel(data.alert),r_.small(),display::collegeAlertBaseline,
                        DisplayRenderer::alertAccent(data.alert),128,display::center,display::collegeAlertPillWidth-16);
        }
        r_.background_=nullptr;
        r_.backgroundContext_=nullptr;
        lastWarning_=data.alert.warning;lastCurrent_=data.alert.current;lastState_=data.alert.state;
        lastKnown_=data.alert.lastKnown;lastPreviouslyActive_=data.alert.previouslyActive;lastLevel_=data.alert.level;
        valid_=true;
    }

private:
    DisplayRenderer& r_;
    bool valid_=false,night_=false,lastWarning_=false,lastCurrent_=false,lastPreviouslyActive_=false;
    State lastState_=State::Unknown,lastKnown_=State::Unknown;
    ThreatLevel lastLevel_=ThreatLevel::Unknown;

    static Pixel background(void* context,int,int){
        const auto* self=static_cast<const CollegeLogoRenderer*>(context);
        return self->night_?display::collegeNightNavy:display::collegeNavy;
    }
};
} // namespace geekdesk
