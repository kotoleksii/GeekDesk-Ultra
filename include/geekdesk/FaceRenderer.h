#pragma once
#include "DisplayRenderer.h"
#include <cmath>
namespace geekdesk {
// Additional faces share the original row buffer, fonts and weather symbol renderer.
class FaceRenderer {
public:
    explicit FaceRenderer(DisplayRenderer& r):r_(r){}
    void invalidate(){valid_=false;}
    void render(const DisplayData& d,Screen screen,bool night){
        r_.backgroundColor_=display::black;
        r_.background_=nullptr;r_.backgroundContext_=nullptr;
        // Defense in depth for direct rendering outside the screen dispatcher.
        if(d.alert.warning){if(valid_)r_.invalidate();r_.render(d,false);valid_=false;return;}
        const bool clear=d.alert.current&&d.alert.state==State::Clear;
        const bool time=DisplayRenderer::validTime(d);
        const bool sameTime=time==time_&&d.hour==hour_&&d.minute==minute_;
        const bool sameDate=d.day==day_&&d.month==month_&&d.weekday==weekday_;
        const bool sameWeather=d.weatherKnown==known_&&d.weatherFresh==fresh_&&d.temperature==temp_&&d.icon==icon_;
        const bool full=!valid_||screen_!=screen||night_!=night;
        const Pixel fg=display::text(night),muted=display::secondary(night);
        if(full||(screen==Screen::Analog&&!sameTime)){
            r_.background_=nullptr;r_.s_.fill(0,0,240,display::faceFooterTop,display::black);
        }
        if(screen==Screen::Analog){
            if(full||!sameTime){
                analog(d,time,fg,muted,night);
                r_.collegeLogoMark(display::homeCollegeMarkX,display::homeCollegeMarkY,
                                   display::collegeLogoBadgeSide,
                                   night?display::collegeNightGold:display::collegeGold,display::black);
            }
        }else if(full||!sameTime||!sameDate||!sameWeather){
            // Each module owns its rounded surface; redraw only dirty modules.
            modular(d,time,fg,muted,night,full||!sameTime,full||!sameWeather,full||!sameDate||time!=time_);
            if(full||!sameTime){
                r_.background_=&FaceRenderer::background;r_.backgroundContext_=this;
                r_.collegeLogoMark(display::homeCollegeMarkX,display::homeCollegeMarkY,
                                   display::collegeLogoBadgeSide,
                                   night?display::collegeNightGold:display::collegeGold,display::faceCard);
                r_.background_=nullptr;r_.backgroundContext_=nullptr;
            }
        }
        if(full||clear!=clear_){r_.clear(0,display::faceFooterTop,240,240-display::faceFooterTop);r_.centered(clear?"Тривоги немає":"Стан тривоги невідомий",r_.small(),display::faceFooterBaseline,clear?display::safeGreen:display::caution);}
        screen_=screen;night_=night;time_=time;hour_=d.hour;minute_=d.minute;day_=d.day;month_=d.month;weekday_=d.weekday;known_=d.weatherKnown;fresh_=d.weatherFresh;temp_=d.temperature;icon_=d.icon;clear_=clear;valid_=true;
    }
private:
    DisplayRenderer& r_; bool valid_=false,night_=false,time_=false,known_=false,fresh_=false,clear_=false;
    uint8_t hour_=0,minute_=0,day_=0,month_=0,weekday_=0;int16_t temp_=0;Screen screen_=Screen::Analog;DisplayData::WeatherIcon icon_=DisplayData::WeatherIcon::Unknown;
    // Integer subpixel coverage; no per-pixel floating-point square root or framebuffer.
    void stroke(int ax,int ay,int bx,int by,int width,Pixel color){
        const int radius=width*2,dx=(bx-ax)*4,dy=(by-ay)*4,len=dx*dx+dy*dy;
        int left=(ax<bx?ax:bx)-width,right=(ax>bx?ax:bx)+width;
        int top=(ay<by?ay:by)-width,bottom=(ay>by?ay:by)+width;
        if(left<0)left=0;
        if(right>239)right=239;
        if(top<0)top=0;
        if(bottom>=display::faceFooterTop)bottom=display::faceFooterTop-1;
        for(int y=top;y<=bottom;++y){int start=left;unsigned n=0;
        for(int x=left;x<=right;++x){unsigned count=0;
            for(int sy=1;sy<4;sy+=2)for(int sx=1;sx<4;sx+=2){const int px=(x-ax)*4+sx,py=(y-ay)*4+sy,dot=px*dx+py*dy;
                bool inside;if(dot<=0||!len)inside=px*px+py*py<=radius*radius;else if(dot>=len){const int ex=px-dx,ey=py-dy;inside=ex*ex+ey*ey<=radius*radius;}else{const int64_t cross=int64_t(px)*dy-int64_t(py)*dx;inside=cross*cross<=int64_t(radius)*radius*len;}count+=inside;}
            if(count){if(!n)start=x;r_.row_[n++]=DisplayRenderer::shade(color,(count*15+2)/4);}
            if(n&&(!count||n==80||x==right)){r_.s_.span(start,y,r_.row_,n);n=0;}
        }}
    }
    void radial(double turn,int from,int to,int width,Pixel color){const double a=turn*6.283185307179586;const double x=std::sin(a),y=-std::cos(a);stroke(120+int(std::lround(x*from)),display::analogCenterY+int(std::lround(y*from)),120+int(std::lround(x*to)),display::analogCenterY+int(std::lround(y*to)),width,color);}
    void analog(const DisplayData& d,bool time,Pixel fg,Pixel muted,bool night){
        for(unsigned i=0;i<60;++i)radial(i/60.0,i%5?92:87,95,i%5?1:2,i%5?(night?muted:display::faceTick):fg);
        r_.centered("12",r_.medium(),46,fg);r_.centered("3",r_.medium(),112,fg,128,194,30);r_.centered("6",r_.medium(),178,fg);r_.centered("9",r_.medium(),112,fg,128,46,30);
        if(time){radial((d.hour%12+d.minute/60.0)/12.0,0,49,7,fg);radial(d.minute/60.0,0,64,4,fg);stroke(120,display::analogCenterY,120,display::analogCenterY,8,fg);}
        else r_.centered("Час невідомий",r_.small(),112,muted);
    }
    struct Card {int x,y,w,h;Pixel color;};
    Card cards_[3]{};
    static bool contains(const Card& c,int x,int y){if(x<c.x||x>=c.x+c.w||y<c.y||y>=c.y+c.h)return false;constexpr int radius=12;const int dx=x<c.x+radius?c.x+radius-x:x>=c.x+c.w-radius?x-(c.x+c.w-radius-1):0;const int dy=y<c.y+radius?c.y+radius-y:y>=c.y+c.h-radius?y-(c.y+c.h-radius-1):0;return dx*dx+dy*dy<=radius*radius;}
    static Pixel background(void* ctx,int x,int y){auto* self=static_cast<FaceRenderer*>(ctx);for(auto& c:self->cards_)if(contains(c,x,y))return c.color;return display::black;}
    static DisplayRenderer::Font metric(){return {kFaceMetricGlyphs,sizeof(kFaceMetricGlyphs)/sizeof(Glyph),kFaceMetricPixels};}
    static DisplayRenderer::Font faceClock(){return {kFaceClockGlyphs,sizeof(kFaceClockGlyphs)/sizeof(Glyph),kFaceClockPixels};}
    void modular(const DisplayData& d,bool time,Pixel fg,Pixel muted,bool night,bool clockDirty,bool weatherDirty,bool dateDirty){
        const Pixel card=night?display::nightCard:display::faceCard;
        cards_[0]={8,8,224,99,card};cards_[1]={8,114,109,96,night?card:display::faceWeatherCard};cards_[2]={123,114,109,96,card};
        const bool dirty[]={clockDirty,weatherDirty,dateDirty};
        for(unsigned i=0;i<3;++i)if(dirty[i]){const auto& c=cards_[i];for(int y=c.y;y<c.y+c.h;++y){int a=c.x,b=c.x+c.w-1;while(a<b&&!contains(c,a,y))++a;while(b>a&&!contains(c,b,y))--b;r_.s_.fill(a,y,b-a+1,1,c.color);}}
        r_.background_=&FaceRenderer::background;r_.backgroundContext_=this;
        char b[24];if(clockDirty){if(time)std::snprintf(b,sizeof(b),"%02u:%02u",unsigned(d.hour),unsigned(d.minute));else std::snprintf(b,sizeof(b),"−−:−−");
        r_.centered(b,faceClock(),81,fg,128,120,204);}
        if(weatherDirty){
        r_.centered("Погода",r_.small(),133,night?muted:display::weatherMuted,128,d.weatherKnown?43:62,d.weatherKnown?62:99);
        if(d.weatherKnown&&d.temperature>=-100&&d.temperature<=100){if(d.temperature<0)std::snprintf(b,sizeof(b),"−%d°",-int(d.temperature));else std::snprintf(b,sizeof(b),"%d°",int(d.temperature));r_.weatherSymbol(94,132,d.icon,fg,night,display::faceWeatherIconSide);r_.centered(b,DisplayRenderer::textAdvance(b,metric())<=99?metric():r_.compact(),182,fg,128,62,99);if(!d.weatherFresh)r_.centered("Неактуально",r_.small(),202,night?muted:display::caution,128,62,99);}else r_.centered("Недоступна",r_.small(),175,fg,128,62,99);}
        if(dateDirty){
        static const char* months[]={"Січень","Лютий","Березень","Квітень","Травень","Червень","Липень","Серпень","Вересень","Жовтень","Листопад","Грудень"};
        static const char* days[]={"Понеділок","Вівторок","Середа","Четвер","П’ятниця","Субота","Неділя"};
        if(time&&d.month>=1&&d.month<=12&&d.day>=1&&d.day<=31&&d.weekday<7){r_.centered(months[d.month-1],r_.small(),132,night?muted:display::critical,128,177,99);std::snprintf(b,sizeof(b),"%u",unsigned(d.day));r_.centered(b,metric(),184,fg,128,177,99);r_.centered(days[d.weekday],r_.small(),202,muted,128,177,99);}else r_.centered("Немає дати",r_.small(),175,muted,128,177,99);}
        r_.background_=nullptr;r_.backgroundContext_=nullptr;
    }
};
}
