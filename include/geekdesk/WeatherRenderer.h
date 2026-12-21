#pragma once
#include "DisplayRenderer.h"
#include "FaceRenderer.h"
#include "CollegeLogoRenderer.h"
#include "SilenceRenderer.h"
#include "WeatherCore.h"
#include "WeatherAtmosphere.h"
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
                      clock.alert.current&&clock.alert.state==State::Clear?"Тривоги немає":"Стан тривоги невідомий");
        m.alertColor=clock.alert.warning?DisplayRenderer::alertAccent(clock.alert):
                     clock.alert.current&&clock.alert.state==State::Clear?display::safeGreen:display::caution;
        std::snprintf(m.city,sizeof(m.city),"%s",city?city:"Запоріжжя");
        if(v.known){m.count=v.sample.count>5?5:v.sample.count;for(unsigned i=0;i<m.count;++i){auto& slot=m.hours[i];const auto& h=v.sample.hours[i];slot.temperature=h.temperature;slot.sky=h.sky;slot.day=h.day;uint8_t hr=0;slot.hour=localHour&&localHour(h.utc,v.sample.utcOffset,hr)&&hr<24?int8_t(hr):-1;}}
        if(valid_&&same(m,last_))return;
        const bool footerOnly=valid_&&sameWeatherContent(m,last_);
        last_=m;valid_=true;r_.invalidate();
        // Background spans are emitted directly. The row buffer remains 160 bytes for text.
        for(int y=footerOnly?display::weatherFooterTop:0;y<240;++y)for(int x=0;x<240;x+=80){for(int i=0;i<80;++i)r_.row_[i]=bg(x+i,y);r_.s_.span(x,y,r_.row_,80);}
        r_.background_=&WeatherRenderer::background;r_.backgroundContext_=this;
        Pixel fg=display::text(night),muted=night?display::nightMuted:display::weatherMuted;
        if(!footerOnly){
        r_.collegeLogoMark(display::homeCollegeMarkX,display::homeCollegeMarkY,display::collegeLogoBadgeSide,
                           night?display::collegeNightGold:display::collegeGold,bg(display::homeCollegeMarkX,display::homeCollegeMarkY));
        r_.centered(m.city,r_.medium(),display::weatherCityBaseline,fg,sizeof(m.city),138,184);
        char b[64];
        if(m.known){
            r_.weatherSymbol(display::weatherHeroIconX,display::weatherHeroIconY,
                             weatherIcon(m.sky,m.day),fg,night,display::weatherHeroIconSide);
            formatTemp(b,sizeof(b),m.temperature);
            r_.centered(b,temperatureFont(),display::weatherTempBaseline,fg);
            r_.centered(conditionLabel(m.sky),r_.small(),display::weatherConditionBaseline,fg);
            if(m.daily){char high[16],low[16];formatTemp(high,sizeof(high),m.high);formatTemp(low,sizeof(low),m.low);
                std::snprintf(b,sizeof(b),"Макс. %s  ·  Мін. %s",high,low);
                r_.centered(b,r_.small(),display::weatherRangeBaseline,muted);}
            if(m.count){
                const unsigned shown=m.count>3?3:m.count;
                const int centers[3]={60,120,180};
                for(unsigned i=0;i<shown;++i){
                    const unsigned index=shown==3?(i==0?0:i==1?m.count/2:m.count-1):i;
                    const auto& slot=m.hours[index];const int x=shown==3?centers[i]:display::center+(int(i)*2-int(shown-1))*30;
                    if(slot.hour>=0)std::snprintf(b,sizeof(b),"%02d:00",int(slot.hour));else std::snprintf(b,sizeof(b),"--:--");
                    r_.centered(b,r_.small(),display::weatherHourBaseline,muted,48,x,display::forecastWidth);
                    r_.weatherSymbol(x,display::weatherIconY,weatherIcon(slot.sky,slot.day),fg,night,
                                     display::weatherHourlyIconSide);
                    formatTemp(b,sizeof(b),slot.temperature);
                    r_.centered(b,r_.small(),display::weatherHourlyTempBaseline,fg,48,x,display::forecastWidth);
                }
            }else r_.centered("Прогноз недоступний",r_.small(),display::weatherIconY,muted);
        }else{
            r_.centered("−−°",temperatureFont(),display::weatherTempBaseline,fg);
            r_.centered("Погода недоступна",r_.small(),display::weatherConditionBaseline,muted);
            r_.centered("Прогноз недоступний",r_.small(),display::weatherIconY,muted);
        }
        }
        const bool stale=m.known&&!m.fresh;
        if(stale)r_.centered("Неактуально",r_.small(),display::weatherFreshnessBaseline,display::caution,
                             48,display::weatherFreshnessCenterX,display::weatherFreshnessWidth);
        r_.centered(m.alertStatus,r_.small(),display::weatherAlertBaseline,m.alertColor,128,
                    display::weatherAlertCenterX,display::weatherAlertWidth);
        r_.background_=nullptr;r_.backgroundContext_=nullptr;
    }
private:
    struct Slot{int16_t temperature=0;Condition sky=Condition::Unknown;int8_t hour=-1;bool day=false;};
    struct Model{char city[96]{},alertStatus[48]{};bool known=false,fresh=false,daily=false,day=false,night=false;Pixel alertColor=display::caution;Condition sky=Condition::Unknown;int16_t temperature=0,low=0,high=0;uint8_t count=0;Slot hours[5];};
    DisplayRenderer& r_;Model last_;bool valid_=false;
    static bool same(const Model& a,const Model& b){return a.fresh==b.fresh&&a.alertColor==b.alertColor&&std::strcmp(a.alertStatus,b.alertStatus)==0&&sameWeatherContent(a,b);}
    static bool sameWeatherContent(const Model& a,const Model& b){if(std::strcmp(a.city,b.city)||a.known!=b.known||a.daily!=b.daily||a.day!=b.day||a.night!=b.night||a.sky!=b.sky||a.temperature!=b.temperature||a.low!=b.low||a.high!=b.high||a.count!=b.count)return false;for(unsigned i=0;i<a.count;++i){const auto& x=a.hours[i];const auto& y=b.hours[i];if(x.temperature!=y.temperature||x.sky!=y.sky||x.hour!=y.hour||x.day!=y.day)return false;}return true;}
    static DisplayRenderer::Font temperatureFont(){return {kWeatherGlyphs,sizeof(kWeatherGlyphs)/sizeof(Glyph),kWeatherPixels};}
    static void formatTemp(char* b,size_t n,int16_t t){if(t<0)std::snprintf(b,n,"−%d°",-int(t));else std::snprintf(b,n,"%d°",int(t));}
    // Interpolate a small immutable cloud field; no heap or framebuffer.
    static unsigned cloudDensity(int x,int y){
        const unsigned xx=unsigned(x<0?0:x>239?239:x),yy=unsigned(y<0?0:y>239?239:y);
        const unsigned ix=xx/4,iy=yy/4,fx=xx%4,fy=yy%4;
        const auto* p=kAtmosphereCloud+iy*kAtmosphereGrid+ix;
        const unsigned a=DisplayRenderer::readByte(p);
        const unsigned b=DisplayRenderer::readByte(p+1),c=DisplayRenderer::readByte(p+kAtmosphereGrid),d=DisplayRenderer::readByte(p+kAtmosphereGrid+1);
        return ((a*(4-fx)+b*fx)*(4-fy)+(c*(4-fx)+d*fx)*fy+8)/16;
    }
    Pixel atmosphere(int x,int y)const{
        const unsigned k=unsigned(y<0?0:y>239?239:y);
        unsigned red=0,green=0,blue=0,strength=0;
        if(!last_.known)return dither(x,y,9+k*10/239,17+k*15/239,30+k*23/239);
        if(!last_.day){red=8+k*15/239;green=14+k*20/239;blue=26+k*32/239;strength=last_.sky==Condition::Clear?0:24;}
        else switch(last_.sky){
            case Condition::Clear:red=18+k*24/239;green=67+k*35/239;blue=125+k*40/239;break;
            case Condition::PartlyCloudy:red=18+k*24/239;green=61+k*33/239;blue=116+k*39/239;strength=27;break;
            case Condition::Rain:case Condition::Drizzle:case Condition::Thunder:red=16+k*18/239;green=27+k*23/239;blue=45+k*31/239;strength=22;break;
            case Condition::Snow:case Condition::Fog:red=36+k*18/239;green=50+k*19/239;blue=66+k*25/239;strength=23;break;
            default:red=25+k*18/239;green=42+k*24/239;blue=65+k*29/239;strength=23;break;
        }
        const unsigned glow=strength?cloudDensity(x,y)*strength/255:0;
        return dither(x,y,red+glow,green+glow,blue+glow);
    }
    Pixel bg(int x,int y)const{
        if(y>=display::weatherFooterTop)return last_.night?display::black:display::weatherFooter;
        return last_.night?display::black:atmosphere(x,y);
    }
    static Pixel dither(int x,int y,unsigned red,unsigned green,unsigned blue){
        // Ordered 2x2 dithering reduces visible RGB565 gradient banding.
        const unsigned t=((x&1)?2U:0U)^((y&1)?3U:0U);
        unsigned r=red+2*t,g=green+t,b=blue+2*t;return rgb(r>255?255:r,g>255?255:g,b>255?255:b);
    }
    static Pixel background(void* ctx,int x,int y){return static_cast<WeatherRenderer*>(ctx)->bg(x,y);}

};
class ScreenRenderer {
public:
    explicit ScreenRenderer(Surface& s):clock_(s),weather_(clock_),faces_(clock_),logo_(clock_),silence_(clock_){}
    void render(const DisplayData& d,const WeatherView& w,const char* city,Screen preferred,bool night,LocalHour hour,bool allowAlertOverride=false){
        const Screen screen=preferred==Screen::Warning?Screen::Warning:normalScreen(preferred);
        if(screen!=previous_){clock_.invalidate();weather_.invalidate();faces_.invalidate();logo_.invalidate();silence_.invalidate();previous_=screen;}
        DisplayData data=d;
        data.weatherKnown=w.known;data.weatherFresh=w.fresh;data.temperature=w.sample.temperature;
        data.icon=weatherIcon(w.sample.sky,w.sample.day);
        if(screen==Screen::CollegeLogo)logo_.render(data,night,allowAlertOverride);
        else if(screen==Screen::Silence)silence_.render(data,night,allowAlertOverride);
        else if(screen==Screen::Weather)weather_.render(data,w,city,night,hour,allowAlertOverride);
        else if(screen==Screen::Analog||screen==Screen::Modular)faces_.render(data,screen,night);
        else clock_.render(data,night,screen==Screen::Warning);
    }
private:DisplayRenderer clock_;WeatherRenderer weather_;FaceRenderer faces_;CollegeLogoRenderer logo_;SilenceRenderer silence_;Screen previous_=Screen::Clock;
};
} // namespace geekdesk
