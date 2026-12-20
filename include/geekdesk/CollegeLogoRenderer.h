#pragma once
#include "DisplayRenderer.h"

namespace geekdesk {
class CollegeLogoRenderer {
public:
    explicit CollegeLogoRenderer(DisplayRenderer& renderer):r_(renderer){}
    void invalidate(){valid_=false;}

    void render(const DisplayData& data,bool night){
        if(data.alert.warning){
            if(valid_)r_.invalidate();
            r_.render(data,false);
            valid_=false;
            return;
        }
        if(valid_&&night_==night)return;
        night_=night;
        const Pixel bg=night?display::collegeNightNavy:display::collegeNavy;
        const Pixel mark=night?display::collegeNightGold:display::collegeGold;
        const Pixel copy=night?display::collegeNightCopy:display::collegeCopy;
        r_.background_=&CollegeLogoRenderer::background;
        r_.backgroundContext_=this;
        r_.s_.fill(0,0,display::width,display::height,bg);
        const int side=display::collegeLogoCanvasSide;
        r_.collegeLogoMark((display::width-side)/2,12,side,mark,bg);
        r_.centered("ЗАПОРІЗЬКИЙ",r_.small(),190,copy);
        r_.centered("ЕЛЕКТРОТЕХНІЧНИЙ",r_.small(),207,copy);
        r_.centered("ФАХОВИЙ КОЛЕДЖ",r_.small(),224,copy);
        r_.background_=nullptr;
        r_.backgroundContext_=nullptr;
        valid_=true;
    }

private:
    DisplayRenderer& r_;
    bool valid_=false,night_=false;

    static Pixel background(void* context,int,int){
        const auto* self=static_cast<const CollegeLogoRenderer*>(context);
        return self->night_?display::collegeNightNavy:display::collegeNavy;
    }
};
} // namespace geekdesk
