#pragma once
#include "DisplayPolicy.h"
#include "DisplayGlyphs.h"
#include "DisplayGlyphsAlert.h"
#include "Motion.h"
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
    // Repaints only the clock colon and the alert accent bar at a new intensity; never delays a state change.
    void motion(const DisplayData& d,bool night,uint32_t ms,bool enabled){
        if(!initialized_)return;
        const uint8_t colon=motion::colonLevel(ms,enabled),bar=motion::barLevel(ms,enabled);
        const bool warning=d.alert.warning;
        if(warningScreen_){
            if(bar!=barLevel_){barLevel_=bar;s_.fill(0,0,display::width,display::alertBarHeight,pulsed(screenAccent(d.alert)));}
            return;
        }
        if(colon!=colonLevel_&&validTime(d)){colonLevel_=colon;int x=display::clockLeft;
            for(unsigned i=0;i<2;++i)x+=find(large(),i?'0'+d.hour%10:'0'+d.hour/10).advance;
            const auto g=find(large(),':');clear(x,display::clockTop,g.advance,display::clockBottom-display::clockTop);glyph(large(),g,x,display::clockBaseline,colonColor());}
        if(warning&&bar!=barLevel_){barLevel_=bar;s_.fill(display::homeAlertBarX,display::homeAlertBarY,display::homeAlertBarWidth,display::homeAlertBarHeight,pulsed(alertAccent(d.alert)));}
        (void)night;
    }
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
            if(stateChanged)alertScreen(d);
            if(territoryChanged){clear(display::alertTerritoryX,display::alertHeaderTop,display::alertTerritoryWidth,display::alertHeaderHeight);leftText(d.territory,body(),display::alertTerritoryX,display::alertHeaderBaseline,display::alertHeaderText,display::alertTerritoryWidth);}
            if(timeChanged){clear(display::alertTimeX,display::alertHeaderTop,display::alertTimeWidth,display::alertHeaderHeight);char b[16];if(validTime(d))std::snprintf(b,sizeof(b),"%02u:%02u",unsigned(d.hour),unsigned(d.minute));else std::snprintf(b,sizeof(b),"−−:−−");rightText(b,body(),display::alertTimeRight,display::alertHeaderBaseline,display::alertHeaderMuted,display::alertTimeWidth);}
        }else{
            if(dateChanged){clear(0,display::clockDateTop,display::width,display::clockDateBottom-display::clockDateTop);date(d,muted,tint);}
            if(timeChanged)clock(d,fg,full);
            if(weatherChanged){clear(0,display::clockWeatherTop,display::homeStatusDividerX,
                                     display::clockWeatherBottom-display::clockWeatherTop);weather(d,fg,muted,tint);}
            if(stateChanged){
                clear(display::homeStatusDividerX+1,display::clockWeatherTop,
                      display::width-display::homeStatusDividerX-1,
                      display::clockWeatherBottom-display::clockWeatherTop);
                alertStatus(d);
            }
            if(full){
                s_.fill(display::flatMargin,display::headerRuleY,display::flatRuleWidth,1,display::flatRule);
                s_.fill(display::flatMargin,display::homeLowerRuleY,display::flatRuleWidth,1,display::flatRule);
                s_.fill(display::homeStatusDividerX,display::homeStatusDividerTop,1,
                        display::homeStatusDividerBottom-display::homeStatusDividerTop,
                        display::homeStatusDivider);
            }
            if(stateChanged){
                // A bold accent replaces the hairline over the status column, so an alert
                // stays visible even without a card; the hairline returns when it clears.
                const bool accentBar=d.alert.warning;
                s_.fill(display::homeAlertBarX,display::homeAlertBarY,display::homeAlertBarWidth,display::homeAlertBarHeight,
                        accentBar?pulsed(alertAccent(d.alert)):backgroundColor_);
                if(!accentBar)s_.fill(display::homeAlertBarX,display::homeLowerRuleY,display::homeAlertBarWidth,1,display::flatRule);
            }
        }
        previous_=d;previous_.territory[sizeof(previous_.territory)-1]=0;night_=tint;warningScreen_=warning;initialized_=true;
    }
private:
    friend class WeatherRenderer;
    friend class FaceRenderer;
    friend class CollegeLogoRenderer;
    friend class SilenceRenderer;
    friend struct RendererTestAccess;
    using Background = Pixel (*)(void*,int,int);
    Background background_=nullptr; void* backgroundContext_=nullptr;
    struct Font { const Glyph* glyphs; unsigned count; const uint8_t* pixels; };
    static Font small(){return {kSmallGlyphs,sizeof(kSmallGlyphs)/sizeof(Glyph),kSmallPixels};}
    static Font medium(){return {kMediumGlyphs,sizeof(kMediumGlyphs)/sizeof(Glyph),kMediumPixels};}
    static Font body(){return {kBodyGlyphs,sizeof(kBodyGlyphs)/sizeof(Glyph),kBodyPixels};}
    static Font title(){return {kTitleGlyphs,sizeof(kTitleGlyphs)/sizeof(Glyph),kTitlePixels};}
    static Font compact(){return {kCompactGlyphs,sizeof(kCompactGlyphs)/sizeof(Glyph),kCompactPixels};}
    static Font large(){return {kLargeGlyphs,sizeof(kLargeGlyphs)/sizeof(Glyph),kLargePixels};}
    static constexpr Pixel black=display::black,red=display::critical,amber=display::caution;
    Surface& s_; DisplayData previous_; bool initialized_=false,night_=false,warningScreen_=false;
    Pixel backgroundColor_=black;
    uint8_t colonLevel_=255,barLevel_=255;
    static Pixel mix(Pixel c,Pixel bg,unsigned a){return static_cast<Pixel>(((((c>>11)&31)*a+((bg>>11)&31)*(255-a)+127)/255<<11)|((((c>>5)&63)*a+((bg>>5)&63)*(255-a)+127)/255<<5)|(((c&31)*a+(bg&31)*(255-a)+127)/255));}
    Pixel colonColor()const{return mix(display::collegeGold,backgroundColor_,colonLevel_);}
    Pixel pulsed(Pixel accent)const{return mix(accent,backgroundColor_,barLevel_);}
    Pixel row_[80]; // Largest glyph row is smaller than 80 pixels (160 bytes).
    void clear(int x,int y,int w,int h){s_.fill(x,y,w,h,backgroundColor_);}
    void roundedRect(int x,int y,int w,int h,int radius,Pixel color){
        if(radius<0)radius=0;
        if(radius>h/2)radius=h/2;
        for(int row=0;row<h;++row){
            const int edge=row<radius?radius-row:row>=h-radius?row-(h-radius)+1:0;
            int inset=0;
            while(inset<radius&&(radius-inset)*(radius-inset)+edge*edge>radius*radius)++inset;
            s_.fill(x+inset,y+row,w-2*inset,1,color);
        }
    }
    void capsule(int x,int y,int w,int h,Pixel color){roundedRect(x,y,w,h,h/2,color);}
    // A stale warning whose last state is no longer Active is shown without a level.
    static bool retainedWarning(const View& alert){
        const State kind=alert.current?alert.state:alert.lastKnown;
        return alert.previouslyActive&&kind!=State::Active;
    }
    static ThreatLevel shownLevel(const View& alert){return retainedWarning(alert)?ThreatLevel::Unknown:alert.level;}
    static Pixel screenAccent(const View& alert){
        const ThreatLevel level=shownLevel(alert);
        return level==ThreatLevel::Red?red:level==ThreatLevel::Yellow?display::threatYellow:display::caution;
    }
    struct AlertText { const char* title1; const char* title2; const char* sub; const char* action1; const char* action2; };
    static AlertText alertText(const View& alert){
        const State kind=alert.current?alert.state:alert.lastKnown;
        const bool retained=retainedWarning(alert);
        const bool prelim=kind==State::Preliminary&&!retained;
        const ThreatLevel level=shownLevel(alert);
        AlertText t{"Тривога","невідома","Повітряна загроза","Перейдіть","в укриття"};
        if(level==ThreatLevel::Red){t.title1="Червоний";t.title2="рівень";}
        else if(level==ThreatLevel::Yellow){t.title1="Жовтий";t.title2="рівень";}
        else if(retained){}
        else if(prelim){t.title1="Попередня";t.title2="загроза";}
        else if(kind==State::Partial){t.title1="Часткова";t.title2="тривога";}
        else if(kind==State::Active){t.title1="Повітряна";t.title2="тривога";}
        if(retained)t.sub="Стан уточнюється";
        else if(!alert.current)t.sub="Очікуємо оновлення";
        else if(kind==State::Partial)t.sub="Окремі райони";
        else if(prelim)t.sub="Попередня загроза";
        if(prelim){t.action1="Перевірте";t.action2="сповіщення";}
        return t;
    }
    // Full-screen alert: accent bar, header, icon with two-line level, one cause line, one action.
    void alertScreen(const DisplayData& d){
        const ThreatLevel level=shownLevel(d.alert);
        const Pixel accent=screenAccent(d.alert);
        const AlertText t=alertText(d.alert);
        clear(0,0,display::width,display::alertHeaderTop);
        clear(0,display::alertRuleY,display::width,display::height-display::alertRuleY);
        s_.fill(0,0,display::width,display::alertBarHeight,pulsed(accent));
        collegeLogoMark(display::alertMarkX,display::alertMarkY,display::alertMarkSide,display::collegeGold,black);
        s_.fill(display::alertMarginX,display::alertRuleY,display::alertRuleWidth,1,display::alertRule);
        const uint8_t* mask=level==ThreatLevel::Yellow?kAlertYellowMask:level==ThreatLevel::Red?kAlertRedMask:kAlertUnknownMask;
        for(int y=0;y<display::alertIconSide;++y){
            for(int x=0;x<display::alertIconSide;++x)row_[x]=shade(accent,coverage(mask,display::alertIconSize,unsigned(display::alertIconSide),unsigned(x),unsigned(y)),black);
            s_.span(display::alertMarginX,display::alertIconY+y,row_,unsigned(display::alertIconSide));
        }
        leftText(t.title1,title(),display::alertTitleX,display::alertTitle1Baseline,accent,display::alertTitleWidth);
        leftText(t.title2,title(),display::alertTitleX,display::alertTitle2Baseline,accent,display::alertTitleWidth);
        leftText(t.sub,body(),display::alertMarginX,display::alertSubBaseline,display::alertSubText,display::alertRuleWidth);
        s_.fill(display::alertMarginX,display::alertSubRuleY,display::alertRuleWidth,1,display::alertRule);
        leftText(t.action1,title(),display::alertMarginX,display::alertAction1Baseline,display::foreground,display::alertRuleWidth);
        leftText(t.action2,title(),display::alertMarginX,display::alertAction2Baseline,display::foreground,display::alertRuleWidth);
    }
    static const char* alertLabel(const View& alert){
        if(!alert.current)return "Тривога · уточнюємо";
        const State kind=alert.state;
        if(kind==State::Preliminary)return "Попередня загроза";
        if(kind==State::Partial)return "Часткова тривога";
        if(alert.level==ThreatLevel::Yellow)return "Жовтий рівень";
        return "Повітряна тривога";
    }
    static Pixel alertAccent(const View& alert){
        if(!alert.current)return display::caution;
        if(alert.level==ThreatLevel::Yellow)return display::threatYellow;
        if(alert.level==ThreatLevel::Red)return display::criticalOnNavy;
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
    static void homeAlertLines(const View& alert,const char*& first,const char*& second){
        first="Стан";second="невідомий";
        if(alert.current&&alert.state==State::Clear){first="Тривоги";second="немає";}
        else if(alert.warning&&!alert.current){first="Тривога";second="уточнюємо";}
        else if(alert.current&&alert.state==State::Preliminary){first="Загроза";second="попередня";}
        else if(alert.current&&alert.state==State::Partial){first="Тривога";second="часткова";}
        else if(alert.current&&alert.state==State::Active&&alert.level==ThreatLevel::Yellow){first="Жовтий";second="рівень";}
        else if(alert.current&&alert.state==State::Active){first="Тривога";second="повітряна";}
    }
    void alertStatus(const DisplayData& d){
        const bool clearState=d.alert.current&&d.alert.state==State::Clear;
        const Pixel accent=d.alert.warning?alertAccent(d.alert):clearState?display::safeGreen:amber;
        const char* first;const char* second;homeAlertLines(d.alert,first,second);
        if(clearState)checkIcon(display::homeAlertIconCenterX,display::homeAlertIconCenterY,accent);
        else warningIconAt(display::homeAlertIconCenterX,display::homeAlertIconCenterY,
                           display::homeAlertIconSide,accent,
                           d.alert.current?d.alert.level:ThreatLevel::Unknown);
        leftText(first,body(),display::homeAlertTitleX,display::homeAlertTitleBaseline,accent,display::homeAlertTitleWidth);
        leftText(second,body(),display::homeAlertSubtitleX,display::homeAlertSubtitleBaseline,accent,display::homeAlertSubtitleWidth);
    }
    void checkIcon(int centerX,int centerY,Pixel color){
        int x0=centerX-7,y0=centerY-1,x1=centerX-2,y1=centerY+5;
        int dx=x1>=x0?x1-x0:x0-x1,sx=x0<x1?1:-1;
        int dy=y1>=y0?y1-y0:y0-y1,sy=y0<y1?1:-1,err=dx-dy;
        for(;;){s_.fill(x0,y0,2,2,color);if(x0==x1&&y0==y1)break;const int twice=2*err;
            if(twice>-dy){err-=dy;x0+=sx;}if(twice<dx){err+=dx;y0+=sy;}}
        x0=centerX-2;y0=centerY+5;x1=centerX+8;y1=centerY-6;
        dx=x1>=x0?x1-x0:x0-x1;sx=x0<x1?1:-1;
        dy=y1>=y0?y1-y0:y0-y1;sy=y0<y1?1:-1;err=dx-dy;
        for(;;){s_.fill(x0,y0,2,2,color);if(x0==x1&&y0==y1)break;const int twice=2*err;
            if(twice>-dy){err-=dy;x0+=sx;}if(twice<dx){err+=dx;y0+=sy;}}
    }
    void warningIconAt(int centerX,int centerY,int side,Pixel accent,ThreatLevel level){
        if(side<=0||side>48)return;
        const uint8_t* mask=level==ThreatLevel::Yellow?kAlertYellowMask:
                            level==ThreatLevel::Red?kAlertRedMask:kAlertUnknownMask;
        const int left=centerX-side/2,top=centerY-side/2;
        for(int y=0;y<side;++y){
            for(int x=0;x<side;++x)row_[x]=shade(accent,coverage(mask,display::alertIconSize,unsigned(side),unsigned(x),unsigned(y)),backgroundColor_);
            s_.span(left,top+y,row_,unsigned(side));}
    }
    void collegeLogoMark(int x,int y,int size,Pixel color,Pixel bg){
        if(size<=0||size>240)return;
        for(int dy=0;dy<size;++dy){
            for(int offset=0;offset<size;offset+=80){
                const unsigned count=unsigned(size-offset<80?size-offset:80);
                for(unsigned i=0;i<count;++i){
                    const unsigned alpha=coverage(kCollegeLogoMask,kCollegeLogoMaskSide,unsigned(size),unsigned(offset)+i,unsigned(dy));
                    const int px=x+offset+int(i),py=y+dy;
                    const Pixel base=background_?background_(backgroundContext_,px,py):bg;
                    row_[i]=shade(color,alpha,base);
                }
                s_.span(x+offset,y+dy,row_,count);
            }
        }
    }
    // Area-weighted 4-bit coverage of one target pixel for a square mask drawn at any size.
    static unsigned coverage(const uint8_t* mask,unsigned side,unsigned size,unsigned col,unsigned row){
        const unsigned x0=col*side,x1=x0+side,y0=row*side,y1=y0+side;
        unsigned sum=0;
        for(unsigned sy=y0/size;sy*size<y1;++sy){
            const unsigned top=sy*size,wy=(top+size<y1?top+size:y1)-(top>y0?top:y0);
            for(unsigned sx=x0/size;sx*size<x1;++sx){
                const unsigned left=sx*size,wx=(left+size<x1?left+size:x1)-(left>x0?left:x0);
                const unsigned index=sy*side+sx,packed=readByte(mask+index/2);
                sum+=wx*wy*(index%2?packed&15:packed>>4);
            }
        }
        return (sum+side*side/2)/(side*side);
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
        for(unsigned i=0;i<5;++i){auto g=find(large(),now[i]);if(full||now[i]!=old[i]){clear(x,display::clockTop,g.advance,display::clockBottom-display::clockTop);glyph(large(),g,x,display::clockBaseline,i==2?colonColor():fg);}x+=g.advance;}
    }
    // Left-aligned text: the line starts at x and is clipped to maxWidth with an ellipsis.
    void leftText(const char* t,Font f,int x,int baseline,Pixel c,int maxWidth){
        int w=textAdvance(t,f);if(w>maxWidth)w=maxWidth;
        centered(t,f,baseline,c,128,x+w/2,maxWidth);
    }
    void rightText(const char* t,Font f,int right,int baseline,Pixel c,int maxWidth){
        int w=textAdvance(t,f);if(w>maxWidth)w=maxWidth;
        centered(t,f,baseline,c,128,right-w/2,maxWidth);
    }
    void date(const DisplayData& d,Pixel c,bool tint){
        static const char* weekdays[]={"Понеділок","Вівторок","Середа","Четвер","П’ятниця","Субота","Неділя"};
        static const char* months[]={"січня","лютого","березня","квітня","травня","червня","липня","серпня","вересня","жовтня","листопада","грудня"};
        char top[24],bottom[32];
        if(!validTime(d)||d.weekday>6||d.month<1||d.month>12||d.day<1||d.day>31){
            std::snprintf(top,sizeof(top),"Очікуємо");std::snprintf(bottom,sizeof(bottom),"синхронізацію");
        }else{
            std::snprintf(top,sizeof(top),"%s",weekdays[d.weekday]);
            std::snprintf(bottom,sizeof(bottom),"%u %s",unsigned(d.day),months[d.month-1]);
        }
        leftText(top,medium(),display::clockDateX,display::clockDateBaseline,display::text(tint),display::clockDateTextWidth);
        leftText(bottom,small(),display::clockDateX,display::clockDateLineBaseline,c,display::clockDateTextWidth);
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
    void weatherSymbol(int x,int y,DisplayData::WeatherIcon kind,Pixel monochrome,bool tint,int size){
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
        if(size<=0||size>80)return;
        const Pixel primary=tint?monochrome:display::cloud,secondary=tint?monochrome:accent;
        const int left=x-size/2,top=y-size/2;
        for(int row=0;row<size;++row){
            for(int col=0;col<size;++col){
                const Pixel base=background_?background_(backgroundContext_,left+col,top+row):backgroundColor_;
                const unsigned pa=coverage(mask,kWeatherIconSize,unsigned(size),unsigned(col),unsigned(row));
                const unsigned sa=coverage(mask+kWeatherIconLayerBytes,kWeatherIconSize,unsigned(size),unsigned(col),unsigned(row));
                row_[col]=kind==I::Thunder?shade(secondary,sa,shade(primary,pa,base)):shade(primary,pa,shade(secondary,sa,base));
            }
            s_.span(left,top+row,row_,unsigned(size));
        }
    }
    void weather(const DisplayData& d,Pixel fg,Pixel muted,bool tint){
        const bool known=d.weatherKnown&&d.temperature>=-100&&d.temperature<=100;
        char b[16];
        if(!known)std::snprintf(b,sizeof(b),"−−°");
        else if(d.temperature<0)std::snprintf(b,sizeof(b),"−%d°",-int(d.temperature));
        else if(d.temperature>0)std::snprintf(b,sizeof(b),"%d°",int(d.temperature));
        else std::snprintf(b,sizeof(b),"0°");
        centered(b,compact(),display::clockWeatherBaseline,known?fg:muted,128,
                 display::homeWeatherTempCenterX,display::homeWeatherTempWidth);
        if(known&&d.icon!=DisplayData::WeatherIcon::Unknown)
            weatherSymbol(display::homeWeatherIconX,display::homeWeatherIconY,d.icon,fg,tint,
                          display::homeWeatherIconSide);
        if(known&&!d.weatherFresh){
            const int cx=display::homeWeatherIconX+10,cy=display::homeWeatherIconY-15;
            s_.fill(cx-2,cy-2,5,5,backgroundColor_);
            s_.fill(cx-1,cy-2,3,1,amber);s_.fill(cx-2,cy-1,5,3,amber);s_.fill(cx-1,cy+2,3,1,amber);
        }
    }
};
} // namespace geekdesk
