#pragma once
#include "DisplayPolicy.h"
#include "DisplayGlyphs.h"
#include "DisplayTokens.h"
#include "CollegeLogoMask.h"
#include "AlertIcons.h"
#include "WeatherIcons.h"
#include <cstring>
#include <cstdio>
namespace geekdesk {
struct Surface {
    virtual ~Surface() = default;
    virtual void fill(int x,int y,int w,int h,Pixel color)=0;
    // The implementation must consume the span synchronously, in native RGB565 order.
    virtual void span(int x,int y,const Pixel* pixels,unsigned n)=0;
};
struct DisplayData {
    bool timeValid=false;
    uint8_t hour=0,minute=0,weekday=0,day=0,month=0; // Monday=0; calendar from the time-zone adapter.
    bool weatherKnown=false,weatherFresh=false;
    int16_t temperature=0;
    enum class WeatherIcon:uint8_t { Unknown, Sun, Cloud, Rain, Snow, Fog, Moon, PartlyDay, PartlyNight, Drizzle, Thunder } icon=WeatherIcon::Unknown;
    View alert={State::Unknown,false,false,false};
    // Always NUL-terminated, UTF-8, validated by the caller. Long labels are safely truncated.
    char territory[96]="Запоріжжя";
};
class DisplayRenderer {
public:
    explicit DisplayRenderer(Surface& s):s_(s){}
    void invalidate(){ initialized_=false; }
    void render(const DisplayData& d,bool night,bool fullWarningScreen=true) {
        const bool warning=d.alert.warning&&fullWarningScreen;
        const bool tint=night && !warning;
        // Keep the Home canvas on the exact college brand color in both day and night modes.
        // Night mode still dims the foreground, mark and weather card independently.
        backgroundColor_=warning?black:display::collegeNavy;
        const bool full=!initialized_||warning!=warningScreen_||tint!=night_;
        const bool timeChanged=full||d.timeValid!=previous_.timeValid||d.hour!=previous_.hour||d.minute!=previous_.minute;
        const bool dateChanged=full||validTime(d)!=validTime(previous_)||d.day!=previous_.day||d.month!=previous_.month||d.weekday!=previous_.weekday;
        const bool stateChanged=full||d.alert.state!=previous_.alert.state||d.alert.current!=previous_.alert.current||d.alert.previouslyActive!=previous_.alert.previouslyActive||d.alert.lastKnown!=previous_.alert.lastKnown||d.alert.level!=previous_.alert.level;
        const bool territoryChanged=full||std::strncmp(d.territory,previous_.territory,sizeof(d.territory))!=0;
        const bool weatherChanged=full||d.weatherKnown!=previous_.weatherKnown||d.weatherFresh!=previous_.weatherFresh||d.temperature!=previous_.temperature||d.icon!=previous_.icon;
        if(full)s_.fill(0,0,240,240,backgroundColor_);
        const Pixel fg=display::text(tint), muted=display::secondary(tint);
        if(warning){
            if(stateChanged){
                clear(0,0,display::width,display::alertTerritoryTop);
                const State kind=d.alert.current?d.alert.state:d.alert.lastKnown;
                const bool retained=d.alert.previouslyActive&&kind!=State::Active;
                const auto level=retained?ThreatLevel::Unknown:d.alert.level;
                const Pixel accent=level==ThreatLevel::Red?red:level==ThreatLevel::Yellow?display::threatYellow:fg;
                warningIcon(accent,level);
                centered(level==ThreatLevel::Red?"Червоний рівень":level==ThreatLevel::Yellow?"Жовтий рівень":"Тривога",medium(),display::alertTitleBaseline,accent);
                centered(level==ThreatLevel::Yellow?(kind==State::Preliminary&&!retained?"Попередня загроза":"Жовтий рівень"):level==ThreatLevel::Red?"Повітряна загроза":kind==State::Preliminary&&!retained?"Попередня загроза":"Рівень невідомий",small(),display::alertSubtitleBaseline,muted);
                if(!d.alert.current)centered("Очікуємо оновлення",small(),display::alertFreshnessBaseline,fg);
                if(retained)centered("Стан уточнюється",small(),display::alertScopeBaseline,muted);
                else if(kind==State::Partial)centered("Окремі райони / громади",small(),display::alertScopeBaseline,muted);
                centered(kind==State::Preliminary&&!retained?"Перевірте сповіщення":"Перейдіть в укриття",kind==State::Preliminary&&!retained?small():medium(),display::alertActionBaseline,fg);
                collegeLogoMark(display::collegeLogoBadgeX,display::collegeLogoBadgeY,display::collegeLogoBadgeSide,display::collegeGold,black);
            }
            if(territoryChanged){clear(0,display::alertTerritoryTop,display::width,display::alertTimeTop-display::alertTerritoryTop);centered(d.territory,small(),display::alertTerritoryBaseline,muted,sizeof(d.territory));}
            if(timeChanged){clear(0,display::alertTimeTop,display::width,display::height-display::alertTimeTop);char b[16];if(validTime(d))std::snprintf(b,sizeof(b),"%02u:%02u",unsigned(d.hour),unsigned(d.minute));else std::snprintf(b,sizeof(b),"−−:−−");centered(b,small(),display::alertTimeBaseline,muted);}
        }else{
            if(dateChanged){clear(0,display::clockDateTop,display::width,display::clockDateBottom-display::clockDateTop);date(d,muted,tint);}
            if(timeChanged)clock(d,fg,full);
            if(weatherChanged){clear(0,display::clockWeatherTop,display::width,display::clockWeatherBottom-display::clockWeatherTop);weather(d,fg,muted,tint);}
            if(stateChanged){
                clear(0,display::clockStatusTop,display::width,display::height-display::clockStatusTop);
                if(d.alert.warning)alertStatus(d,tint);
                else {const bool ok=d.alert.current&&d.alert.state==State::Clear;centered(ok?"Тривоги немає":"Стан тривоги невідомий",small(),display::clockStatusBaseline,tint?muted:ok?muted:amber);}
            }
        }
        previous_=d;previous_.territory[sizeof(previous_.territory)-1]=0;night_=tint;warningScreen_=warning;initialized_=true;
    }
private:
    friend class WeatherRenderer;
    friend class FaceRenderer;
    friend class CollegeLogoRenderer;
    using Background = Pixel (*)(void*,int,int);
    Background background_=nullptr; void* backgroundContext_=nullptr;
    struct Font { const Glyph* glyphs; unsigned count; const uint8_t* pixels; };
    static Font small(){return {kSmallGlyphs,sizeof(kSmallGlyphs)/sizeof(Glyph),kSmallPixels};}
    static Font medium(){return {kMediumGlyphs,sizeof(kMediumGlyphs)/sizeof(Glyph),kMediumPixels};}
    static Font compact(){return {kCompactGlyphs,sizeof(kCompactGlyphs)/sizeof(Glyph),kCompactPixels};}
    static Font large(){return {kLargeGlyphs,sizeof(kLargeGlyphs)/sizeof(Glyph),kLargePixels};}
    static constexpr Pixel black=display::black,red=display::critical,amber=display::caution;
    Surface& s_; DisplayData previous_; bool initialized_=false,night_=false,warningScreen_=false;
    Pixel backgroundColor_=black,homeCardColor_=display::homeWeatherCard;
    Pixel row_[80]; // Largest glyph row is smaller than 80 pixels (160 bytes).
    void clear(int x,int y,int w,int h){s_.fill(x,y,w,h,backgroundColor_);}
    void capsule(int x,int y,int w,int h,Pixel color){
        const int radius=h/2;
        for(int row=0;row<h;++row){
            const int edge=row<radius?radius-row:row>=h-radius?row-(h-radius)+1:0;
            int inset=0;
            while(inset<radius&&(radius-inset)*(radius-inset)+edge*edge>radius*radius)++inset;
            s_.fill(x+inset,y+row,w-2*inset,1,color);
        }
    }
    static const char* alertLabel(const View& alert){
        if(!alert.current)return "Тривога · очікуємо оновлення";
        const State kind=alert.state;
        if(kind==State::Preliminary)return "Попередня загроза";
        if(kind==State::Partial)return "Часткова тривога";
        if(alert.level==ThreatLevel::Yellow)return "Жовтий рівень";
        return "Повітряна тривога";
    }
    static Pixel alertAccent(const View& alert){
        if(!alert.current)return display::caution;
        if(alert.level==ThreatLevel::Yellow)return display::threatYellow;
        if(alert.level==ThreatLevel::Red)return display::critical;
        return display::caution;
    }
    static Pixel alertBackground(const View& alert,bool tint){
        const State kind=alert.current?alert.state:alert.lastKnown;
        if(!alert.current)return tint?display::alertPillUnknownNight:display::alertPillUnknown;
        if(alert.level==ThreatLevel::Yellow)return tint?display::alertPillYellowNight:display::alertPillYellow;
        if(alert.level==ThreatLevel::Red)return tint?display::alertPillNight:display::alertPill;
        if(kind==State::Preliminary||kind==State::Partial)return tint?display::alertPillCautionNight:display::alertPillCaution;
        return tint?display::alertPillUnknownNight:display::alertPillUnknown;
    }
    void alertStatus(const DisplayData& d,bool tint){
        const char* label=alertLabel(d.alert);
        const Pixel accent=alertAccent(d.alert);
        capsule(display::alertPillX,display::alertPillY,display::alertPillWidth,display::alertPillHeight,
                alertBackground(d.alert,tint));
        const int dotX=display::alertPillX+16,dotY=display::alertPillY+6;
        s_.fill(dotX+2,dotY,5,1,accent);s_.fill(dotX+1,dotY+1,7,4,accent);s_.fill(dotX+2,dotY+5,5,1,accent);
        centered(label,small(),display::clockStatusBaseline,accent,128,display::center+7,160);
    }
    void collegeLogoMark(int x,int y,int size,Pixel color,Pixel bg){
        if(size<=0||size>240)return;
        for(int dy=0;dy<size;++dy){
            const unsigned sy=unsigned((uint64_t(dy)*kCollegeLogoMaskSide)/unsigned(size));
            for(int offset=0;offset<size;offset+=80){
                const unsigned count=unsigned(size-offset<80?size-offset:80);
                for(unsigned i=0;i<count;++i){
                    const unsigned sx=unsigned((uint64_t(offset+int(i))*kCollegeLogoMaskSide)/unsigned(size));
                    const unsigned index=sy*kCollegeLogoMaskSide+sx;
                    const uint8_t packed=readByte(kCollegeLogoMask+index/2);
                    const unsigned alpha=index%2?packed&15:packed>>4;
                    row_[i]=shade(color,alpha,bg);
                }
                s_.span(x+offset,y+dy,row_,count);
            }
        }
    }
    static Glyph readGlyph(const Glyph* g){Glyph out;
#ifdef ARDUINO_ARCH_ESP8266
        memcpy_P(&out,g,sizeof(out));
#else
        out=*g;
#endif
        return out;}
    static uint8_t readByte(const uint8_t* p){
#ifdef ARDUINO_ARCH_ESP8266
        return pgm_read_byte(p);
#else
        return *p;
#endif
    }
    static Glyph find(Font f,uint16_t cp){unsigned lo=0,hi=f.count;while(lo<hi){unsigned m=(lo+hi)/2;auto g=readGlyph(f.glyphs+m);if(g.code<cp)lo=m+1;else hi=m;}if(lo<f.count){auto g=readGlyph(f.glyphs+lo);if(g.code==cp)return g;}if(cp!='?')return find(f,'?');return {0,0,0,0,8,0,0};}
    static uint16_t next(const char*& p,const char* end){unsigned a=static_cast<uint8_t>(*p++); if(a<128)return a;unsigned n=a>=0xC2&&a<=0xDF?1:a>=0xE0&&a<=0xEF?2:0; if(!n||end-p<static_cast<int>(n))return '?'; unsigned cp=a&(n==1?31:15);for(unsigned i=0;i<n;++i){unsigned b=static_cast<uint8_t>(*p);if((b&0xc0)!=0x80)return '?';++p;cp=(cp<<6)|(b&63);}return static_cast<uint16_t>(cp);}
    static Pixel shade(Pixel c,unsigned alpha,Pixel bg=0){return static_cast<Pixel>(((((c>>11)&31)*alpha+((bg>>11)&31)*(15-alpha)+7)/15<<11)|((((c>>5)&63)*alpha+((bg>>5)&63)*(15-alpha)+7)/15<<5)|(((c&31)*alpha+(bg&31)*(15-alpha)+7)/15));}
    void glyph(Font f,Glyph g,int x,int baseline,Pixel c){
        if(g.w>80)return;
        for(unsigned y=0;y<g.h;++y){int yy=baseline+g.y+y;if(yy<0||yy>=display::height)continue;int xx=x+g.x;for(unsigned i=0;i<g.w;++i){unsigned k=y*g.w+i;unsigned b=readByte(f.pixels+g.offset+k/2);row_[i]=shade(c,k%2?b&15:b>>4,background_?background_(backgroundContext_,xx+int(i),yy):backgroundColor_);}
            int start=xx<0?-xx:0;int end=xx+g.w>display::width?display::width-xx:g.w;if(start<end)s_.span(xx+start,yy,row_+start,static_cast<unsigned>(end-start));}
    }
    static int textAdvance(const char* t,Font f){
        const char* end=t+std::strlen(t);int width=0;
        while(t<end)width+=find(f,next(t,end)).advance;
        return width;
    }
    void centered(const char* t,Font f,int y,Pixel c,size_t maxBytes=128,int centerX=display::center,int maxWidth=display::textWidth){
        size_t n=0;while(n<maxBytes&&t[n])++n;const char* end=t+n;const char* p=t;int width=0;const char* cut=t;bool truncated=false;const auto ell=find(f,0x2026);
        while(p<end){const char* before=p;auto g=find(f,next(p,end));if(width+g.advance>maxWidth){cut=before;truncated=true;break;}width+=g.advance;cut=p;}
        if(truncated){p=t;width=0;while(p<cut){const char* before=p;auto g=find(f,next(p,cut));if(width+g.advance+ell.advance>maxWidth){cut=before;break;}width+=g.advance;}width+=ell.advance;}
        int x=centerX-width/2;p=t;while(p<cut){auto g=find(f,next(p,cut));glyph(f,g,x,y,c);x+=g.advance;}if(truncated)glyph(f,ell,x,y,c);
    }
    static bool validTime(const DisplayData& d){return d.timeValid&&d.hour<24&&d.minute<60;}
    static void clockCodes(const DisplayData& d,uint16_t (&codes)[5]){
        if(!validTime(d)){codes[0]=codes[1]=codes[3]=codes[4]=0x2212;codes[2]=':';return;}
        codes[0]='0'+d.hour/10;codes[1]='0'+d.hour%10;codes[2]=':';codes[3]='0'+d.minute/10;codes[4]='0'+d.minute%10;
    }
    void clock(const DisplayData& d,Pixel fg,bool full){
        uint16_t now[5],old[5];clockCodes(d,now);clockCodes(previous_,old);int x=display::clockLeft;
        for(unsigned i=0;i<5;++i){auto g=find(large(),now[i]);if(full||now[i]!=old[i]){clear(x,display::clockTop,g.advance,display::clockBottom-display::clockTop);glyph(large(),g,x,display::clockBaseline,fg);}x+=g.advance;}
    }
    void date(const DisplayData& d,Pixel c,bool tint){
        static const char* weekdays[]={"Понеділок","Вівторок","Середа","Четвер","П’ятниця","Субота","Неділя"};
        static const char* months[]={"січня","лютого","березня","квітня","травня","червня","липня","серпня","вересня","жовтня","листопада","грудня"};
        char b[80];
        if(!validTime(d)||d.weekday>6||d.month<1||d.month>12||d.day<1||d.day>31)std::snprintf(b,sizeof(b),"Очікуємо синхронізацію");
        else std::snprintf(b,sizeof(b),"%s, %u %s",weekdays[d.weekday],unsigned(d.day),months[d.month-1]);
        centered(b,small(),display::clockDateBaseline,c,128,display::clockDateCenterX,display::clockDateTextWidth);
        collegeLogoMark(display::homeCollegeMarkX,display::homeCollegeMarkY,display::homeCollegeMarkSide,
                        tint?display::collegeNightGold:display::collegeGold,backgroundColor_);
    }
    // Antialiased original monochrome pictograms; fixed 48-pixel row storage.
    void warningIcon(Pixel accent,ThreatLevel level){
        const uint8_t* mask=level==ThreatLevel::Yellow?kAlertYellowMask:level==ThreatLevel::Red?kAlertRedMask:kAlertUnknownMask;
        for(unsigned y=0;y<display::alertIconSize;++y){
            for(unsigned x=0;x<display::alertIconSize;++x){const unsigned i=y*display::alertIconSize+x;const unsigned b=readByte(mask+i/2);row_[x]=shade(accent,i%2?b&15:b>>4);}
            s_.span(display::center-display::alertIconSize/2,display::alertIconTop+int(y),row_,display::alertIconSize);
        }
    }
    // Both information faces use exactly the same antialiased weather symbols.
    void weatherSymbol(int x,int y,DisplayData::WeatherIcon kind,Pixel monochrome,bool tint){
        using I=DisplayData::WeatherIcon;
        const uint8_t* mask=nullptr; Pixel accent=display::sun;
        switch(kind){
            case I::Sun: mask=kWeatherSunIcon;break;
            case I::Moon: mask=kWeatherMoonIcon;break;
            case I::PartlyDay: mask=kWeatherPartlyDayIcon;break;
            case I::PartlyNight: mask=kWeatherPartlyNightIcon;accent=display::cloud;break;
            case I::Cloud: mask=kWeatherCloudIcon;break;
            case I::Fog: mask=kWeatherFogIcon;break;
            case I::Drizzle: mask=kWeatherDrizzleIcon;accent=display::rain;break;
            case I::Rain: mask=kWeatherRainIcon;accent=display::rain;break;
            case I::Snow: mask=kWeatherSnowIcon;accent=display::cloud;break;
            case I::Thunder: mask=kWeatherThunderIcon;break;
            default:return;
        }
        const Pixel primary=tint?monochrome:display::cloud,secondary=tint?monochrome:accent;
        const int left=x-kWeatherIconSize/2,top=y-kWeatherIconSize/2;
        for(int row=0;row<kWeatherIconSize;++row){
            for(int col=0;col<kWeatherIconSize;++col){
                const unsigned k=unsigned(row*kWeatherIconSize+col);
                const auto a=readByte(mask+k/2),b=readByte(mask+kWeatherIconLayerBytes+k/2);
                const Pixel base=background_?background_(backgroundContext_,left+col,top+row):backgroundColor_;
                const unsigned pa=k%2?a&15:a>>4,sa=k%2?b&15:b>>4;
                row_[col]=kind==I::Thunder?shade(secondary,sa,shade(primary,pa,base)):shade(primary,pa,shade(secondary,sa,base));
            }
            s_.span(left,top+row,row_,kWeatherIconSize);
        }
    }
    void weather(const DisplayData& d,Pixel fg,Pixel muted,bool tint){
        homeCardColor_=tint?display::homeWeatherCardNight:display::homeWeatherCard;
        background_=&DisplayRenderer::homeWeatherBackground;backgroundContext_=this;
        capsule(display::homeWeatherCardX,display::homeWeatherCardY,display::homeWeatherCardWidth,display::homeWeatherCardHeight,homeCardColor_);
        if(!d.weatherKnown||d.temperature < -100||d.temperature>100){
            centered("Погода недоступна",small(),display::clockWeatherBaseline,muted);
            background_=nullptr;backgroundContext_=nullptr;return;
        }
        char b[16];
        if(d.temperature<0)std::snprintf(b,sizeof(b),"−%d°",-int(d.temperature));
        else if(d.temperature>0)std::snprintf(b,sizeof(b),"+%d°",int(d.temperature));
        else std::snprintf(b,sizeof(b),"0°");
        // Keep the symbol and temperature centered together, regardless of sign or width.
        const int tw=textAdvance(b,compact());
        const bool hasIcon=d.icon!=DisplayData::WeatherIcon::Unknown;
        const int left=display::center-(tw+(hasIcon?38:0))/2;
        const int cx=left+14,cy=display::clockWeatherIconY;
        centered(b,compact(),display::clockWeatherBaseline,fg,128,left+(hasIcon?38:0)+tw/2);
        weatherSymbol(cx,cy,d.icon,tint?muted:fg,tint);
        if(!d.weatherFresh)centered("Дані погоди неактуальні",small(),display::clockWeatherFreshnessBaseline,tint?muted:amber);
        background_=nullptr;backgroundContext_=nullptr;
    }
    static Pixel homeWeatherBackground(void* context,int,int){return static_cast<DisplayRenderer*>(context)->homeCardColor_;}
};
} // namespace geekdesk
