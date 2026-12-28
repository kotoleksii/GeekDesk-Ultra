#pragma once
#include "DisplayRenderer.h"
#include "FaceRenderer.h"
#include "CollegeLogoRenderer.h"
#include "SilenceRenderer.h"
#include "WeatherCore.h"
namespace geekdesk {
// Open-Meteo supplies one fixed UTC offset for the whole response.
using LocalHour = bool (*)(uint64_t utc,int32_t utcOffset,uint8_t& hour);
// Provider condition and daylight map identically on every face.
inline DisplayData::WeatherIcon weatherIcon(Condition sky,bool day){
    using I=DisplayData::WeatherIcon;
    switch(sky){
        case Condition::Clear:return day?I::Sun:I::Moon;
        case Condition::PartlyCloudy:return day?I::PartlyDay:I::PartlyNight;
        case Condition::Cloudy:return I::Cloud;
        case Condition::Fog:return I::Fog;
        case Condition::Drizzle:return I::Drizzle;
        case Condition::Rain:return I::Rain;
        case Condition::Snow:return I::Snow;
        case Condition::Thunder:return I::Thunder;
        default:return I::Unknown;
    }
}
class WeatherRenderer {
public:
    explicit WeatherRenderer(DisplayRenderer& renderer):r_(renderer){}
    void invalidate(){valid_=false;}
    void render(const DisplayData& clock,const WeatherView& v,const char* city,bool night,LocalHour localHour,bool allowAlertOverride=false){
        r_.backgroundColor_=display::black;
        // Safety invariant: even a direct weather render cannot hide an active warning.
        if(clock.alert.warning&&!allowAlertOverride){if(valid_)r_.invalidate();r_.render(clock,night);valid_=false;return;}
        Model m; m.known=v.known;m.fresh=v.fresh;m.daily=v.daily;m.day=v.sample.day;m.sky=v.sample.sky;m.temperature=v.sample.temperature;m.low=v.sample.low;m.high=v.sample.high;m.night=night;
        std::snprintf(m.alertStatus,sizeof(m.alertStatus),"%s",clock.alert.warning?DisplayRenderer::alertLabel(clock.alert):
                      clock.alert.current&&clock.alert.state==State::Clear?"Тривоги немає":"Стан невідомий");
        m.alertColor=clock.alert.warning?DisplayRenderer::alertAccent(clock.alert):
                     clock.alert.current&&clock.alert.state==State::Clear?display::safeGreen:display::caution;
        std::snprintf(m.city,sizeof(m.city),"%s",city?city:"Запоріжжя");
        if(v.known){m.count=v.sample.count>5?5:v.sample.count;for(unsigned i=0;i<m.count;++i){auto& slot=m.hours[i];const auto& h=v.sample.hours[i];slot.temperature=h.temperature;slot.sky=h.sky;slot.day=h.day;uint8_t hr=0;slot.hour=localHour&&localHour(h.utc,v.sample.utcOffset,hr)&&hr<24?int8_t(hr):-1;}}
        if(valid_&&same(m,last_))return;
        // Status-only changes (alert label, freshness) repaint just the header strip.
        const bool statusOnly=valid_&&sameWeatherContent(m,last_);
        last_=m;valid_=true;r_.invalidate();
        // Background spans are emitted directly. The row buffer remains 160 bytes for text.
        for(int y=0;y<(statusOnly?display::weatherStatusStripBottom:240);++y)for(int x=0;x<240;x+=80){for(int i=0;i<80;++i)r_.row_[i]=bg(x+i,y);r_.s_.span(x,y,r_.row_,80);}
        r_.background_=&WeatherRenderer::background;r_.backgroundContext_=this;
        Pixel fg=display::text(night),muted=night?display::nightMuted:display::weatherMuted;
        r_.collegeLogoMark(display::homeCollegeMarkX,display::homeCollegeMarkY,display::homeCollegeMarkSide,
                           night?display::collegeNightGold:display::collegeGold,bg(display::homeCollegeMarkX,display::homeCollegeMarkY));
        r_.leftText(m.city,r_.medium(),display::headerTextX,display::weatherCityBaseline,fg,display::headerTextWidth);
        r_.leftText(m.alertStatus,r_.small(),display::headerTextX,display::weatherAlertBaseline,m.alertColor,display::weatherAlertWidth);
        rule(display::headerRuleY);
        char b[64];
        if(statusOnly){}
        else if(m.known){
            r_.weatherSymbol(display::weatherHeroIconX,display::weatherHeroIconY,
                             weatherIcon(m.sky,m.day),fg,night,display::weatherHeroIconSide);
            formatTemp(b,sizeof(b),m.temperature);
            r_.leftText(b,temperatureFont(),display::flatMargin,display::weatherTempBaseline,fg,100);
            r_.leftText(conditionLabel(m.sky),r_.small(),display::flatMargin,display::weatherConditionBaseline,fg,display::flatRuleWidth);
            if(m.daily){char t[16];
                formatTemp(t,sizeof(t),m.high);std::snprintf(b,sizeof(b),"Макс. %s",t);
                r_.rightText(b,r_.small(),display::weatherRangeRight,display::weatherRangeHighBaseline,muted,display::weatherRangeWidth);
                formatTemp(t,sizeof(t),m.low);std::snprintf(b,sizeof(b),"Мін. %s",t);
                r_.rightText(b,r_.small(),display::weatherRangeRight,display::weatherRangeLowBaseline,muted,display::weatherRangeWidth);}
            rule(display::weatherRuleY);
            if(m.count){
                const unsigned shown=m.count>3?3:m.count;
                for(unsigned i=0;i<shown;++i){
                    const unsigned index=shown==3?(i==0?0:i==1?m.count/2:m.count-1):i;
                    const auto& slot=m.hours[index];
                    const int x=shown==3?display::weatherColumnFirstCenter+int(i)*display::weatherColumnStep
                                        :display::center+(int(i)*2-int(shown-1))*display::weatherColumnStep/2;
                    if(i)r_.s_.fill(x-display::weatherColumnStep/2,display::weatherColumnRuleTop,1,
                                    display::weatherColumnRuleBottom-display::weatherColumnRuleTop,display::flatRule);
                    if(slot.hour>=0)std::snprintf(b,sizeof(b),"%02d:00",int(slot.hour));else std::snprintf(b,sizeof(b),"--:--");
                    r_.centered(b,r_.small(),display::weatherHourBaseline,muted,48,x,display::forecastWidth);
                    // Icon and temperature form one pair, centered as a unit in its column.
                    formatTemp(b,sizeof(b),slot.temperature);
                    const int side=display::weatherHourlyIconSide,gap=4,pair=side+gap+DisplayRenderer::textAdvance(b,r_.small());
                    const int left=x-pair/2;
                    r_.weatherSymbol(left+side/2,display::weatherIconY,weatherIcon(slot.sky,slot.day),fg,night,side);
                    r_.leftText(b,r_.small(),left+side+gap,display::weatherHourlyTempBaseline,fg,display::weatherColumnWidth-side-gap-2);
                }
            }else r_.centered("Прогноз недоступний",r_.small(),display::weatherIconY+5,muted);
        }else{
            r_.leftText("−−°",temperatureFont(),display::flatMargin,display::weatherTempBaseline,fg,100);
            r_.leftText("Погода недоступна",r_.small(),display::flatMargin,display::weatherConditionBaseline,muted,display::flatRuleWidth);
            rule(display::weatherRuleY);
            r_.centered("Прогноз недоступний",r_.small(),display::weatherIconY+5,muted);
        }
        if(m.known&&!m.fresh)r_.leftText("Погода неактуальна",r_.small(),display::flatMargin,display::weatherFreshnessBaseline,
                                         display::caution,display::weatherFreshnessWidth);
        r_.background_=nullptr;r_.backgroundContext_=nullptr;
    }
private:
    struct Slot{int16_t temperature=0;Condition sky=Condition::Unknown;int8_t hour=-1;bool day=false;};
    struct Model{char city[96]{},alertStatus[64]{};bool known=false,fresh=false,daily=false,day=false,night=false;Pixel alertColor=display::caution;Condition sky=Condition::Unknown;int16_t temperature=0,low=0,high=0;uint8_t count=0;Slot hours[5];};
    DisplayRenderer& r_;Model last_;bool valid_=false;
    static bool same(const Model& a,const Model& b){return a.fresh==b.fresh&&a.alertColor==b.alertColor&&std::strcmp(a.alertStatus,b.alertStatus)==0&&sameWeatherContent(a,b);}
    static bool sameWeatherContent(const Model& a,const Model& b){if(std::strcmp(a.city,b.city)||a.known!=b.known||a.daily!=b.daily||a.day!=b.day||a.night!=b.night||a.sky!=b.sky||a.temperature!=b.temperature||a.low!=b.low||a.high!=b.high||a.count!=b.count)return false;for(unsigned i=0;i<a.count;++i){const auto& x=a.hours[i];const auto& y=b.hours[i];if(x.temperature!=y.temperature||x.sky!=y.sky||x.hour!=y.hour||x.day!=y.day)return false;}return true;}
    static DisplayRenderer::Font temperatureFont(){return {kWeatherGlyphs,sizeof(kWeatherGlyphs)/sizeof(Glyph),kWeatherPixels};}
    static void formatTemp(char* b,size_t n,int16_t t){if(t<0)std::snprintf(b,n,"−%d°",-int(t));else std::snprintf(b,n,"%d°",int(t));}
    // Brand navy gradient, one row color per scanline: no framebuffer and no per-pixel table.
    Pixel bg(int x,int y)const{
        if(last_.night)return display::black;
        const unsigned k=unsigned(y<0?0:y>239?239:y);
        return dither(x,y,0,38-16*k/239,100-38*k/239);
    }
    static Pixel dither(int x,int y,unsigned red,unsigned green,unsigned blue){
        // Ordered 2x2 dithering reduces visible RGB565 gradient banding.
        const unsigned t=((x&1)?2U:0U)^((y&1)?3U:0U);
        unsigned r=red+2*t,g=green+t,b=blue+2*t;return rgb(r>255?255:r,g>255?255:g,b>255?255:b);
    }
    void rule(int y){r_.s_.fill(display::flatMargin,y,display::flatRuleWidth,1,display::flatRule);}
    static Pixel background(void* ctx,int x,int y){return static_cast<WeatherRenderer*>(ctx)->bg(x,y);}

};
class ScreenRenderer {
public:
    explicit ScreenRenderer(Surface& s):clock_(s),weather_(clock_),faces_(clock_),logo_(clock_),silence_(clock_){}
    void render(const DisplayData& d,const WeatherView& w,const char* city,Screen preferred,bool night,LocalHour hour,bool allowAlertOverride=false,uint8_t bootLevel=255){
        const Screen screen=preferred==Screen::Warning?Screen::Warning:normalScreen(preferred);
        if(screen!=previous_){clock_.invalidate();weather_.invalidate();faces_.invalidate();logo_.invalidate();silence_.invalidate();previous_=screen;}
        DisplayData data=d;
        data.weatherKnown=w.known;data.weatherFresh=w.fresh;data.temperature=w.sample.temperature;
        data.icon=weatherIcon(w.sample.sky,w.sample.day);
        if(screen==Screen::CollegeLogo)logo_.render(data,night,allowAlertOverride);
        // The bounded boot splash is independent of a standing warning.
        else if(screen==Screen::Boot)logo_.boot(bootLevel,night);
        else if(screen==Screen::Silence)silence_.render(data,night,allowAlertOverride);
        else if(screen==Screen::Weather)weather_.render(data,w,city,night,hour,allowAlertOverride);
        else if(screen==Screen::Analog||screen==Screen::Modular)faces_.render(data,screen,night);
        else clock_.render(data,night,screen==Screen::Warning);
    }
    // Motion applies to Home and the full-screen alert only; other screens stay still.
    void motion(const DisplayData& d,Screen preferred,bool night,uint32_t ms,bool enabled){
        const Screen screen=preferred==Screen::Warning?Screen::Warning:normalScreen(preferred);
        if(screen==Screen::Clock||screen==Screen::Warning)clock_.motion(d,night,ms,enabled);
    }
private:DisplayRenderer clock_;WeatherRenderer weather_;FaceRenderer faces_;CollegeLogoRenderer logo_;SilenceRenderer silence_;Screen previous_=Screen::Clock;
};
} // namespace geekdesk
