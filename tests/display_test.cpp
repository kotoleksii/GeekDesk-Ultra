#include <algorithm>
#include <cmath>
#include "geekdesk/DisplayRenderer.h"
#include <array>
#include <fstream>
#include <iostream>
#include <cstdlib>
#include <cstring>
#include <string>
using namespace geekdesk;
static unsigned checks=0;
void check(bool ok,const char* what){if(!ok){std::cerr<<"FAIL: "<<what<<'\n';std::exit(1);}++checks;std::cout<<"PASS: "<<what<<'\n';}
double linearChannel(unsigned value,unsigned max){const double c=double(value)/double(max);return c<=0.04045?c/12.92:std::pow((c+0.055)/1.055,2.4);}
double luminance(Pixel c){return 0.2126*linearChannel((c>>11)&31,31)+0.7152*linearChannel((c>>5)&63,63)+0.0722*linearChannel(c&31,31);}
double contrast(Pixel a,Pixel b){const double x=luminance(a),y=luminance(b);return (std::max(x,y)+0.05)/(std::min(x,y)+0.05);}
struct HostSurface:Surface{
    std::array<Pixel,240*240> pixels{};unsigned writes=0,full=0;
    void fill(int x,int y,int w,int h,Pixel c)override{if(x<0||y<0||w<0||h<0||x+w>240||y+h>240)std::abort();if(w==240&&h==240)++full;for(int j=y;j<y+h;++j)for(int i=x;i<x+w;++i)pixels[j*240+i]=c;writes+=w*h;}
    void span(int x,int y,const Pixel* p,unsigned n)override{if(x<0||y<0||y>=240||x+int(n)>240)std::abort();for(unsigned i=0;i<n;++i)pixels[y*240+x+i]=p[i];writes+=n;}
    void save(const char* dir,const char* file){if(!dir)return;std::ofstream out(std::string(dir)+"/"+file,std::ios::binary);out<<"P6\n240 240\n255\n";for(auto c:pixels){out.put(char(((c>>11)&31)*255/31));out.put(char(((c>>5)&63)*255/63));out.put(char((c&31)*255/31));}}
};
void parity(HostSurface& actual,const DisplayData& data,bool night,const char* label){HostSurface ref;DisplayRenderer renderer(ref);renderer.render(data,night);check(actual.pixels==ref.pixels,label);}
namespace geekdesk {
struct RendererTestAccess {
    static bool hasSmallGlyph(uint16_t cp){return DisplayRenderer::find(DisplayRenderer::small(),cp).code==cp;}
    static uint16_t next(const char*& p,const char* end){return DisplayRenderer::next(p,end);}
    static bool hasMediumGlyph(uint16_t cp){return DisplayRenderer::find(DisplayRenderer::medium(),cp).code==cp;}
    static int mediumAdvance(const char* text){return DisplayRenderer::textAdvance(text,DisplayRenderer::medium());}
    static int bodyAdvance(const char* text){return DisplayRenderer::textAdvance(text,DisplayRenderer::body());}
    static int advance(const char* text){return DisplayRenderer::textAdvance(text,DisplayRenderer::small());}
    static void homeLines(const View& v,const char*& a,const char*& b){DisplayRenderer::homeAlertLines(v,a,b);}
    static const char* label(const View& v){return DisplayRenderer::alertLabel(v);}
    // Lowest and highest rows, relative to the baseline, that any glyph of the text covers.
    static void rows(const char* text,int& top,int& bottom){
        const char* end=text+std::strlen(text);top=0;bottom=0;
        while(text<end){const auto g=DisplayRenderer::find(DisplayRenderer::small(),next(text,end));if(!g.h)continue;top=std::min(top,int(g.y));bottom=std::max(bottom,int(g.y)+int(g.h));}
    }
    static bool alertTextFits(const View& v){
        const auto t=DisplayRenderer::alertText(v);
        const auto ti=DisplayRenderer::title(),bo=DisplayRenderer::body();
        for(const char* line:{t.title1,t.title2,t.action1,t.action2,t.sub}){
            const bool isBody=line==t.sub;const auto f=isBody?bo:ti;
            const char* end=line+std::strlen(line);const char* p=line;
            while(p<end){const uint16_t cp=next(p,end);if(DisplayRenderer::find(f,cp).code!=cp)return false;}
        }
        return DisplayRenderer::textAdvance(t.title1,ti)<=display::alertTitleWidth&&DisplayRenderer::textAdvance(t.title2,ti)<=display::alertTitleWidth
            &&DisplayRenderer::textAdvance(t.action1,ti)<=display::alertRuleWidth&&DisplayRenderer::textAdvance(t.action2,ti)<=display::alertRuleWidth
            &&DisplayRenderer::textAdvance(t.sub,bo)<=display::alertRuleWidth;
    }
    static bool bodyHas(uint16_t cp){return DisplayRenderer::find(DisplayRenderer::body(),cp).code==cp;}
    static unsigned coverage(const uint8_t* mask,unsigned side,unsigned size,unsigned x,unsigned y){return DisplayRenderer::coverage(mask,side,size,x,y);}
};
}
// Every character in a renderer string literal must exist in the generated font.
bool literalsCovered(const char* path){
    std::ifstream in(path);if(!in){std::cerr<<"Missing source: "<<path<<'\n';return false;}
    std::string line;bool ok=true;
    while(std::getline(in,line)){
        bool quoted=false;std::string text;
        for(size_t i=0;i<line.size();++i){
            if(!quoted&&line[i]=='/'&&i+1<line.size()&&line[i+1]=='/')break;
            if(line[i]=='\\'){++i;continue;}
            if(line[i]=='"'){quoted=!quoted;continue;}
            if(quoted)text+=line[i];
        }
        const char* p=text.c_str();const char* end=p+text.size();
        while(p<end){const char* at=p;const uint16_t cp=RendererTestAccess::next(p,end);if(!RendererTestAccess::hasSmallGlyph(cp)){std::cerr<<path<<": no glyph for "<<std::string(at,p)<<'\n';ok=false;}}
    }
    return ok;
}
int main(int argc,char** argv){const char* dir=argc>1?argv[1]:nullptr;HostSurface s;DisplayRenderer r(s);DisplayData d;
    r.render(d,false);check(s.full==1,"cold start draws full screen");check(s.pixels.front()==display::collegeNavy,"HomeView uses the exact college navy canvas");
    check(s.pixels[158*240+40]==display::collegeNavy,"HomeView weather symbol has no surrounding card");
    check(std::count_if(s.pixels.begin(),s.pixels.begin()+40*240,[](Pixel c){return contrast(c,display::collegeNavy)>=3.0;})>=80,"HomeView keeps a clearly visible college signature");
    s.save(dir,"cold.ppm");
    s.writes=0;r.render(d,false);check(s.writes==0,"unchanged frame writes zero pixels");
    d.timeValid=true;d.hour=10;d.minute=21;d.weekday=5;d.day=28;d.month=11;d.weatherKnown=true;d.weatherFresh=true;d.temperature=5;d.icon=DisplayData::WeatherIcon::Cloud;d.alert={State::Clear,true,false,false};r.render(d,false);parity(s,d,false,"valid clock matches cold render");s.save(dir,"clock.ppm");
    int markTop=240,markBottom=-1,dateTop=240,dateBottom=-1;
    for(int y=0;y<display::clockDateBottom;++y)for(int x=0;x<240;++x)if(s.pixels[y*240+x]!=display::collegeNavy){
        if(x<64){markTop=std::min(markTop,y);markBottom=std::max(markBottom,y);}
        else{dateTop=std::min(dateTop,y);dateBottom=std::max(dateBottom,y);}
    }
    check(markBottom>=markTop&&dateBottom>=dateTop&&std::abs((markTop+markBottom)-(dateTop+dateBottom))<=10,"HomeView date and college mark align on one visual header line");
    s.writes=0;d.minute=22;r.render(d,false);check(s.full==1&&s.writes<57600,"minute redraw is partial");std::cout<<"MEASURE: minute pixel writes "<<s.writes<<" (includes overlapping writes)\n";parity(s,d,false,"minute redraw pixel parity");
    d.day=29;d.weekday=6;r.render(d,false);parity(s,d,false,"date change pixel parity");
    d.hour=24;r.render(d,false);parity(s,d,false,"invalid hour pixel parity");d.hour=10;r.render(d,false);
    d.weatherFresh=false;r.render(d,false);parity(s,d,false,"stale weather pixel parity");s.save(dir,"stale-weather.ppm");
    d.weatherKnown=false;r.render(d,false);parity(s,d,false,"unavailable weather pixel parity");
    d.weatherKnown=true;d.weatherFresh=true;d.temperature=-100;d.icon=DisplayData::WeatherIcon::Rain;r.render(d,false);parity(s,d,false,"wide temperature pixel parity");
    // Extreme values must retain a visible gap between icon and text.
    for(int temp=-100;temp<=100;++temp){
        d.temperature=static_cast<int16_t>(temp);d.icon=DisplayData::WeatherIcon::Rain;r.render(d,false);
        int iconRight=-1,textLeft=240;for(int y=display::clockWeatherTop;y<display::clockWeatherBottom;++y)for(int x=0;x<display::homeStatusDividerX;++x){
            const auto c=s.pixels[y*240+x];if(c==display::rain)iconRight=x>iconRight?x:iconRight;
            if(c==display::foreground)textLeft=x<textLeft?x:textLeft;
        }
        if(iconRight<0||textLeft==240||textLeft-iconRight<3){std::cerr<<"Temperature layout: "<<temp<<" iconRight="<<iconRight<<" textLeft="<<textLeft<<'\n';return 1;}
    }
    check(true,"all 201 temperatures separate icon and text");
    d.temperature=-100;r.render(d,false);s.save(dir,"clock-extreme.ppm");parity(s,d,false,"extreme temperature after sequential updates");
    d.icon=DisplayData::WeatherIcon::Unknown;r.render(d,false);parity(s,d,false,"unknown weather icon removes previous icon");
    d.temperature=2;d.icon=DisplayData::WeatherIcon::Cloud;d.hour=23;d.minute=8;r.render(d,true);check(s.full==2,"night transition repaints");check(s.pixels.front()==display::collegeNavy,"night HomeView keeps the exact college brand canvas");check(s.pixels[158*240+40]==display::collegeNavy,"night weather symbol has no surrounding card");check(contrast(display::nightForeground,display::collegeNavy)>=7.0,"night primary text reaches 7:1 contrast on brand navy");check(contrast(display::nightMuted,display::collegeNavy)>=4.5,"night secondary text reaches 4.5:1 contrast on brand navy");check(contrast(display::collegeNightGold,display::collegeNavy)>=3.0,"night college mark reaches 3:1 contrast on brand navy");parity(s,d,true,"night pixel parity");s.save(dir,"night.ppm");
    d.alert={State::Active,true,true,true};r.render(d,true);check(s.full==3,"alert interrupts night");check(s.pixels[100*240]==display::black&&s.pixels[0]!=display::black,"full-screen warning keeps its black canvas under a 4 px accent bar");parity(s,d,true,"alert pixel parity");s.save(dir,"alert.ppm");
    d.alert={State::Unknown,false,true,true};r.render(d,true);parity(s,d,true,"stale active retains warning");s.save(dir,"alert-stale.ppm");
    d.alert={State::Partial,true,true,true};r.render(d,false);parity(s,d,false,"partial cannot replace active warning");
    std::snprintf(d.territory,sizeof(d.territory),"Запорізька область, територіальна громада");r.render(d,false);parity(s,d,false,"long territory clipped safely");s.save(dir,"long-territory.ppm");
    std::snprintf(d.territory,sizeof(d.territory),"Запоріжжя");
    d.alert={State::Partial,true,true,false};r.render(d,false);parity(s,d,false,"partial scope neutral parity");s.save(dir,"alert-partial.ppm");
    check(std::find(s.pixels.begin(),s.pixels.end(),display::threatYellow)==s.pixels.end(),"child scope alone has no yellow pixels");
    d.alert={State::Unknown,false,true,false,State::Partial};r.render(d,false);parity(s,d,false,"stale partial parity");s.save(dir,"alert-partial-stale.ppm");
    d.alert={State::Preliminary,true,true,false};r.render(d,false);parity(s,d,false,"preliminary is neutral");s.save(dir,"alert-preliminary.ppm");
    d.alert={State::Active,true,true,true,State::Active,ThreatLevel::Yellow};r.render(d,false);parity(s,d,false,"yellow warning parity");s.save(dir,"alert-yellow.ppm");
    check(std::find(s.pixels.begin(),s.pixels.end(),display::threatYellow)!=s.pixels.end(),"yellow level uses yellow token");
    d.alert={State::Preliminary,true,true,false,State::Preliminary,ThreatLevel::Yellow};r.render(d,false);parity(s,d,false,"Alerts.in.ua yellow preliminary parity");
    check(std::find(s.pixels.begin(),s.pixels.end(),display::threatYellow)!=s.pixels.end(),"yellow preliminary warning uses yellow token");
    d.alert={State::Active,true,true,true,State::Active,ThreatLevel::Red};r.render(d,false);parity(s,d,false,"level-only change redraws correctly");s.save(dir,"alert-red.ppm");
    const unsigned alertFull=s.full;s.writes=0;d.minute=9;r.render(d,false);parity(s,d,false,"alert time updates independently");check(s.full==alertFull&&s.writes<10000,"alert clock redraw limited to footer");d.minute=8;r.render(d,false);
    check(std::find(s.pixels.begin(),s.pixels.end(),display::critical)!=s.pixels.end(),"red level uses red token");
    check(std::find(s.pixels.begin(),s.pixels.end(),display::collegeGold)!=s.pixels.end(),"college logo mark is visible on the warning screen");
    s.writes=0;r.render(d,true);check(s.writes==0,"night does not change active warning");
    d.alert={State::Unknown,false,true,true,State::Active,ThreatLevel::Yellow};r.render(d,true);parity(s,d,true,"stale yellow parity");s.save(dir,"alert-yellow-stale.ppm");
    d.alert={State::Unknown,false,true,true,State::Active,ThreatLevel::Red};r.render(d,true);parity(s,d,true,"stale red parity");s.save(dir,"alert-red-stale.ppm");
    d.alert={State::Clear,true,false,false};r.render(d,false);parity(s,d,false,"clear restores clock");
    check(std::count(s.pixels.begin()+display::homeStatusDividerX*240,s.pixels.begin()+240*240,display::safeGreen)>=20,"confirmed no-alert state uses a readable green check and label");
    d.alert={State::Unknown,false,false,false};r.render(d,false);parity(s,d,false,"unknown distinct from clear");s.save(dir,"unknown.ppm");
    d.hour=10;d.minute=21;d.weekday=5;d.day=28;d.month=11;d.weatherKnown=true;d.weatherFresh=true;d.temperature=5;d.icon=DisplayData::WeatherIcon::Cloud;
    r.render(d,false);parity(s,d,false,"unknown clock preview pixel parity");s.save(dir,"clock-unknown.ppm");
    r.render(d,true);parity(s,d,true,"unknown night preview pixel parity");s.save(dir,"night-unknown.ppm");
    r.invalidate();r.render(d,false);parity(s,d,false,"invalidate restores full frame");
    {HostSurface home;DisplayRenderer homeRenderer(home);DisplayData active;active.timeValid=true;active.hour=12;active.minute=34;active.weatherKnown=true;active.weatherFresh=true;active.temperature=7;active.icon=DisplayData::WeatherIcon::Cloud;active.alert={State::Active,true,true,true,State::Active,ThreatLevel::Red};homeRenderer.render(active,false,false);unsigned iconPixels=0,labelPixels=0;for(int y=display::homeAlertIconCenterY-12;y<display::homeAlertIconCenterY+12;++y)for(int x=display::homeAlertIconCenterX-12;x<display::homeAlertIconCenterX+12;++x)iconPixels+=home.pixels[y*240+x]==display::criticalOnNavy;for(int y=display::homeAlertTitleBaseline-12;y<display::homeAlertSubtitleBaseline+1;++y)for(int x=display::homeAlertSubtitleX;x<display::homeAlertSubtitleX+display::homeAlertSubtitleWidth;++x)labelPixels+=home.pixels[y*240+x]==display::criticalOnNavy;check(iconPixels>=20,"HomeView active warning uses a red warning icon");check(labelPixels>=20,"HomeView warning label uses the matching alert color");check(std::find(home.pixels.begin(),home.pixels.end(),display::alertPill)==home.pixels.end(),"HomeView warning status has no surrounding capsule");home.save(dir,"home-warning.ppm");}
    d.timeValid=false;d.alert={State::Active,true,true,true};r.render(d,true);parity(s,d,true,"invalid time with warning remains safe");s.save(dir,"alert-no-time.ppm");
    // Exercise every minute including the midnight rollover and verify incremental parity.
    {
        HostSurface sequence,reference;DisplayRenderer live(sequence),cold(reference);DisplayData frame;
        frame.timeValid=true;frame.day=4;frame.month=12;frame.weekday=4;frame.weatherKnown=true;frame.weatherFresh=true;frame.temperature=3;frame.icon=DisplayData::WeatherIcon::Sun;frame.alert={State::Clear,true,false,false};
        for(bool night:{false,true}){
            live.invalidate();live.render(frame,night);unsigned maxWrites=0;
            for(unsigned minute=0;minute<=1440;++minute){frame.hour=(minute%1440)/60;frame.minute=minute%60;sequence.writes=0;live.render(frame,night);cold.invalidate();cold.render(frame,night);
                if(sequence.pixels!=reference.pixels||sequence.writes>=57600){std::cerr<<"Clock parity failure at "<<minute<<" night="<<night<<'\n';return 1;}
                maxWrites=std::max(maxWrites,sequence.writes);
            }
            std::cout<<"MEASURE: maximum clock transition pixel writes "<<maxWrites<<" night="<<night<<'\n';
        }
        check(true,"all 1440 minute transitions plus midnight in both palettes match cold render");
        frame.hour=9;frame.minute=41;live.render(frame,false);sequence.save(dir,"clock-day-new.ppm");
        frame.hour=23;frame.minute=8;frame.temperature=-2;frame.icon=DisplayData::WeatherIcon::Moon;live.render(frame,true);sequence.save(dir,"clock-night-new.ppm");
        frame.temperature=0;frame.icon=DisplayData::WeatherIcon::Fog;live.render(frame,false);sequence.save(dir,"clock-zero.ppm");
        frame.alert={State::Unknown,false,false,false};frame.weatherFresh=false;live.render(frame,true);sequence.save(dir,"clock-double-stale.ppm");
        parity(sequence,frame,true,"weather and alert status coexist in night palette");
        frame.timeValid=false;live.render(frame,true);parity(sequence,frame,true,"invalid clock transition preserves weather and status");
    }
    {
        bool covered=true;
        for(const char* path:{"include/geekdesk/DisplayRenderer.h","include/geekdesk/WeatherRenderer.h","include/geekdesk/WeatherCore.h","include/geekdesk/FaceRenderer.h","include/geekdesk/CollegeLogoRenderer.h","include/geekdesk/SilenceRenderer.h"})covered=literalsCovered(path)&&covered;
        check(covered,"every on-screen label uses characters present in the font");
        const State states[]={State::Unknown,State::Clear,State::Active,State::Partial,State::Preliminary};
        const int pill=std::min(display::silenceAlertTextWidth,std::min(display::weatherAlertWidth,display::collegeAlertPillWidth-16));
        bool homeFits=true,labelFits=true;
        for(State state:states)for(bool current:{false,true})for(bool warning:{false,true})for(auto level:{ThreatLevel::Unknown,ThreatLevel::Yellow,ThreatLevel::Red}){
            const View view(state,current,warning,warning,state,level);const char* first;const char* second;
            RendererTestAccess::homeLines(view,first,second);
            homeFits=homeFits&&RendererTestAccess::bodyAdvance(first)<=display::homeAlertTitleWidth&&RendererTestAccess::bodyAdvance(second)<=display::homeAlertSubtitleWidth;
            if(warning)labelFits=labelFits&&RendererTestAccess::advance(RendererTestAccess::label(view))<=pill;
        }
        check(homeFits,"every Home alert status fits without truncation");
        {bool alertFits=true;const State states2[]={State::Unknown,State::Clear,State::Active,State::Preliminary,State::Partial};
         for(State st:states2)for(State last:states2)for(bool cur:{false,true})for(bool prev:{false,true})for(auto lv:{ThreatLevel::Unknown,ThreatLevel::Yellow,ThreatLevel::Red}){View v(st,cur,true,prev,last,lv);alertFits=alertFits&&RendererTestAccess::alertTextFits(v);}
         check(alertFits,"every full-screen alert text fits its column and has Body and Title glyphs");
         check(RendererTestAccess::bodyHas(0x2212)&&RendererTestAccess::bodyHas(':')&&RendererTestAccess::bodyHas(0x2026),"Body font covers the clock, minus and ellipsis");}
        {// Motion: pulses only the colon and the accent bar, never changes text, and reduce motion restores the exact static frame.
         HostSurface m;DisplayRenderer mr(m);DisplayData md;md.timeValid=true;md.hour=10;md.minute=21;md.weekday=5;md.day=28;md.month=11;md.weatherKnown=true;md.weatherFresh=true;md.temperature=5;md.icon=DisplayData::WeatherIcon::Cloud;md.alert={State::Clear,true,false,false};
         mr.render(md,false);const auto still=m.pixels;m.writes=0;mr.motion(md,false,500,true);
         check(m.writes>0&&m.writes<4000,"motion repaints only the colon region");
         check(m.pixels!=still,"motion changes the colon intensity");
         mr.motion(md,false,0,false);check(m.pixels==still,"reduce motion restores the static frame exactly");
         md.alert={State::Active,true,true,true,State::Active,ThreatLevel::Red};mr.render(md,false,false);const auto home=m.pixels;mr.motion(md,false,500,true);
         check(m.pixels!=home,"active alert bar pulses on Home");mr.motion(md,false,0,false);check(m.pixels==home,"reduce motion restores the Home alert bar");
         mr.render(md,false,true);const auto full=m.pixels;mr.motion(md,false,500,true);check(m.pixels!=full,"full-screen alert bar pulses");mr.motion(md,false,0,false);check(m.pixels==full,"reduce motion restores the full-screen alert bar");
         md.alert={State::Clear,true,false,false};mr.render(md,false);
         {// Flicker guard: the colon is repainted in a single pass (no blank frame) and only when a step changes.
          HostSurface f;DisplayRenderer fr(f);fr.render(md,false);
          struct Recorder:Surface{HostSurface* inner;unsigned fills=0;void fill(int x,int y,int w,int h,Pixel c)override{++fills;inner->fill(x,y,w,h,c);}void span(int x,int y,const Pixel* p,unsigned n)override{inner->span(x,y,p,n);}};
          Recorder rec;rec.inner=&f;DisplayRenderer tracked(rec);tracked.render(md,false);rec.fills=0;tracked.motion(md,false,500,true);
          check(rec.fills==0,"colon pulse paints with spans only, never clearing its area first");
          unsigned changes=0;uint8_t last=motion::colonLevel(0,true);for(uint32_t t=0;t<2000;t+=100){const uint8_t v=motion::colonLevel(t,true);changes+=v!=last;last=v;}
          check(changes<=20&&motion::quantised(247)==240&&motion::quantised(248)==255,"colon level changes in coarse steps");}
         check(motion::wave(0,2000)==0&&motion::wave(1000,2000)==255&&motion::wave(2000,2000)==0,"motion wave reaches 0 and 255 once per period");
         check(motion::colonLevel(0,true)==motion::colonFloor&&motion::colonLevel(1000,true)==255&&motion::colonLevel(123,false)==255,"colon never dims below its floor and is static when reduced");
         check(motion::barLevel(0,true)==motion::barFloor&&motion::barLevel(777,false)==255,"alert bar pulse is subtle and static when reduced");
         check(motion::bootLevel(0,true)==0&&motion::bootLevel(motion::bootFadeMs/2,true)<motion::bootFloor&&motion::bootLevel(3000,false)==255,"boot mark fades in from black and is static when reduced");
         {bool within=true;for(uint32_t t=motion::bootFadeMs;t<20000;t+=37)within=within&&motion::bootLevel(t,true)>=motion::bootFloor;check(within,"boot mark never dims below its floor while breathing");}
         check(motion::fadeInBrightness(0,80,true)==0&&motion::fadeInBrightness(100,80,true)==40&&motion::fadeInBrightness(200,80,true)==80&&motion::fadeInBrightness(0,80,false)==80,"screen fade-in ramps to the target and is skipped when reduced");}
        {auto lum=[](Pixel c){auto f=[](double v){return v<=0.03928?v/12.92:std::pow((v+0.055)/1.055,2.4);};return 0.2126*f(((c>>11)&31)/31.0)+0.7152*f(((c>>5)&63)/63.0)+0.0722*f((c&31)/31.0);};check((lum(display::criticalOnNavy)+0.05)/(lum(display::collegeNavy)+0.05)>=4.5,"red Home status text reaches 4.5:1 on brand navy");}
        check(labelFits,"every compact alert label fits Weather, Logo and Silence");
        {   // Medium-weight identity text: weekdays and the official college name.
            const char* medium[]={"Понеділок","Вівторок","Середа","Четвер","П’ятниця","Субота","Неділя","Очікуємо","Запорізький","електротехнічний","фаховий коледж"};
            bool glyphs=true,fits=true;
            for(const char* text:medium){const char* p=text;const char* end=p+std::strlen(p);while(p<end)glyphs=glyphs&&RendererTestAccess::hasMediumGlyph(RendererTestAccess::next(p,end));
                fits=fits&&RendererTestAccess::mediumAdvance(text)<=(std::strlen(text)>=20?display::collegeCardNameWidth:display::headerTextWidth);}
            check(glyphs,"weekday and college-name characters exist in the Medium font");
            check(fits,"weekdays fit the header and the college name fits its card");
        }
        check(display::homeAlertTitleX+display::homeAlertTitleWidth<=display::width&&display::homeAlertSubtitleX+display::homeAlertSubtitleWidth<=display::width,"Home alert text stays on the panel");
        check(display::homeAlertIconCenterX+display::homeAlertIconSide/2<=display::homeAlertTitleX,"Home alert icon does not overlap its text");
        // Flat Weather layout: header, hairline, hero + condition, hairline, hourly columns.
        int top,bottom;bool separate=true;
        RendererTestAccess::rows("Запоріжжя",top,bottom);
        const int headerBottom=display::weatherAlertBaseline;
        RendererTestAccess::rows("Попередня загроза · уточнюємо",top,bottom);
        separate=separate&&display::weatherAlertBaseline+bottom<display::headerRuleY&&display::weatherCityBaseline<display::weatherAlertBaseline&&headerBottom<display::headerRuleY;
        RendererTestAccess::rows("Мінлива хмарність, Гроза",top,bottom);
        separate=separate&&display::weatherConditionBaseline+top>display::weatherTempBaseline&&display::weatherConditionBaseline+bottom<display::weatherRuleY;
        RendererTestAccess::rows("Макс. −10°",top,bottom);
        separate=separate&&display::weatherRangeHighBaseline+top>display::headerRuleY&&display::weatherRangeLowBaseline+bottom<display::weatherConditionBaseline;
        RendererTestAccess::rows("Погода неактуальна",top,bottom);
        separate=separate&&display::weatherFreshnessBaseline+top>display::headerRuleY&&display::weatherFreshnessBaseline+bottom<display::weatherStatusStripBottom;
        separate=separate&&display::weatherHeroIconY-display::weatherHeroIconSide/2>=display::weatherStatusStripBottom&&display::weatherHeroIconY+display::weatherHeroIconSide/2<display::weatherConditionBaseline-12;
        RendererTestAccess::rows("0123456789:",top,bottom);
        separate=separate&&display::weatherHourBaseline+top>display::weatherRuleY&&display::weatherHourBaseline+bottom<display::weatherIconY-display::weatherHourlyIconSide/2;
        separate=separate&&display::weatherIconY+display::weatherHourlyIconSide/2<=display::height;
        RendererTestAccess::rows("−0123456789°",top,bottom);
        separate=separate&&display::weatherHourlyTempBaseline+bottom<=display::height&&display::weatherColumnRuleBottom<=display::height;
        check(RendererTestAccess::advance("Стан невідомий")<=display::weatherAlertWidth&&RendererTestAccess::advance("Тривоги немає")<=display::weatherAlertWidth&&RendererTestAccess::advance("Погода неактуальна")<=display::weatherFreshnessWidth,"Weather header statuses fit without truncation");
        check(display::weatherHourlyIconSide+4+RendererTestAccess::advance("−100°")<=display::weatherColumnWidth-2,"Weather hourly icon and widest temperature fit one column");
        check(separate,"Weather rows do not overlap and stay on the panel");
        check(display::weatherColumnFirstCenter+2*display::weatherColumnStep+display::weatherColumnStep/2<=display::width,"Weather hourly columns fit the panel");
        bool exact=true,solid=true;uint8_t full[800];std::fill(full,full+800,uint8_t(0xFF));
        for(unsigned y=0;y<40;++y)for(unsigned x=0;x<40;++x){const unsigned i=y*40+x,b=kWeatherRainIcon[i/2];exact=exact&&RendererTestAccess::coverage(kWeatherRainIcon,40,40,x,y)==(i%2?b&15:b>>4);}
        for(unsigned size:{14U,20U,24U,26U,28U,30U,40U,48U})for(unsigned y=0;y<size;++y)for(unsigned x=0;x<size;++x)solid=solid&&RendererTestAccess::coverage(full,40,size,x,y)==15;
        check(exact,"native-size icons keep their exact mask");
        check(solid,"scaled icons keep full coverage at every used size");
    }
    check(sizeof(DisplayRenderer)<512,"renderer object under 512 bytes on host");
    std::cout<<"MEASURE: renderer object "<<sizeof(DisplayRenderer)<<" bytes; glyph masks and metadata "<<sizeof(kSmallPixels)+sizeof(kMediumPixels)+sizeof(kLargePixels)+sizeof(kSmallGlyphs)+sizeof(kMediumGlyphs)+sizeof(kLargeGlyphs)<<" bytes (native alignment)\n";
    std::cout<<checks<<" display checks passed\n";
}
