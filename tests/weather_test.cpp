#include "geekdesk/OpenMeteoDecode.h"
#include "geekdesk/WeatherRenderer.h"
#include <json-c/json.h>
#include <array>
#include <algorithm>
#include <iostream>
#include <fstream>
#include <sstream>
#include <cstdlib>
using namespace geekdesk;
static unsigned checks=0;
void check(bool ok,const char* what){if(!ok){std::cerr<<"FAIL: "<<what<<'\n';std::exit(1);}++checks;std::cout<<"PASS: "<<what<<'\n';}
struct Node {
    json_object* p;
    Node get(const char* k)const{json_object* r=nullptr;return {p&&json_object_object_get_ex(p,k,&r)?r:nullptr};}
    Node at(unsigned i)const{return {p&&json_object_is_type(p,json_type_array)?json_object_array_get_idx(p,i):nullptr};}
    unsigned size()const{return p&&json_object_is_type(p,json_type_array)?json_object_array_length(p):0;}
    bool number(double& d)const{if(!p||(!json_object_is_type(p,json_type_double)&&!json_object_is_type(p,json_type_int)))return false;d=json_object_get_double(p);return true;}
    bool textEquals(const char* s)const{return p&&json_object_is_type(p,json_type_string)&&std::strcmp(json_object_get_string(p),s)==0;}
    bool isNull()const{return !p||json_object_is_type(p,json_type_null);}
};
struct HostSurface:Surface{
    std::array<Pixel,57600> pixels{};unsigned writes=0;
    int minX=240,minY=240,maxX=0,maxY=0;
    void resetTrace(){writes=0;minX=minY=240;maxX=maxY=0;}
    void trace(int x,int y,int w,int h){if(!w||!h)return;if(x<minX)minX=x;if(y<minY)minY=y;if(x+w>maxX)maxX=x+w;if(y+h>maxY)maxY=y+h;}
    bool within(int x,int y,int w,int h)const{return writes&&minX>=x&&minY>=y&&maxX<=x+w&&maxY<=y+h;}
    void fill(int x,int y,int w,int h,Pixel c)override{if(x<0||y<0||w<0||h<0||x+w>240||y+h>240)std::abort();for(int j=y;j<y+h;++j)for(int i=x;i<x+w;++i)pixels[j*240+i]=c;writes+=w*h;trace(x,y,w,h);}
    void span(int x,int y,const Pixel* p,unsigned n)override{if(x<0||y<0||y>=240||x+int(n)>240)std::abort();for(unsigned i=0;i<n;++i)pixels[y*240+x+i]=p[i];writes+=n;trace(x,y,int(n),1);}
    void save(const char* dir,const char* file){if(!dir)return;std::ofstream out(std::string(dir)+"/"+file,std::ios::binary);out<<"P6\n240 240\n255\n";for(auto c:pixels){out.put(char(((c>>11)&31)*255/31));out.put(char(((c>>5)&63)*255/63));out.put(char((c&31)*255/31));}}
};
static bool localHour(uint64_t utc,int32_t utcOffset,uint8_t& h){return localWeatherHour(utc,utcOffset,h);}
int main(int argc,char** argv){const char* dir=argc>1&&argv[1][0]?argv[1]:nullptr;
    json_object* obj=json_object_from_file("tests/fixtures/open-meteo-synthetic.json");check(obj!=nullptr,"fixture parses");Node n{obj};const uint64_t utc=uint64_t(json_object_get_int64(n.get("current").get("time").p));WeatherSample s;
    check(decodeOpenMeteo(n,utc,s),"Open-Meteo schema decodes");check(s.count==6&&s.hours[0].utc>utc&&s.hours[5].utc==s.hours[0].utc+18000,"six future hours");check(s.temperature==5&&s.feels==2&&s.low==1&&s.high==7,"temperature and range");check(s.hours[4].precipitation==-1&&s.hours[5].precipitation==100,"null and maximum precipitation");
    auto* current=n.get("current").p;json_object_object_add(current,"temperature_2m",json_object_new_string("5"));WeatherSample bad;check(!decodeOpenMeteo(n,utc,bad),"reject numeric string");json_object_object_add(current,"temperature_2m",json_object_new_double(5.1));
    json_object_object_add(current,"weather_code",json_object_new_int(42));check(!decodeOpenMeteo(n,utc,bad),"reject unknown WMO code");json_object_object_add(current,"weather_code",json_object_new_int(2));
    auto* pop=n.get("hourly").get("precipitation_probability").p;json_object_array_put_idx(pop,1,json_object_new_int(101));check(!decodeOpenMeteo(n,utc,bad),"reject invalid precipitation");json_object_array_put_idx(pop,1,json_object_new_int(5));
    check(!decodeOpenMeteo(n,utc+4000,bad),"reject obsolete provider timestamp");
    auto* cu=n.get("current_units").p;json_object_object_add(cu,"temperature_2m",json_object_new_string("°F"));check(!decodeOpenMeteo(n,utc,bad),"reject Fahrenheit");json_object_object_add(cu,"temperature_2m",json_object_new_string("°C"));
    auto* hourly=n.get("hourly").p;json_object_object_add(hourly,"weather_code",json_object_new_array());check(!decodeOpenMeteo(n,utc,bad),"reject mismatched array lengths");json_object_put(obj);
    uint8_t hour=0;const uint64_t midnight=1704067200ULL;check(localWeatherHour(midnight,7200,hour)&&hour==2,"provider UTC offset sets local hour");check(localWeatherHour(midnight,-18000,hour)&&hour==19,"negative provider offset crosses previous day");check(localWeatherHour(midnight+23*3600,7200,hour)&&hour==1,"positive offset crosses next day");check(!localWeatherHour(midnight,50401,hour)&&!localWeatherHour(4102444800ULL,0,hour),"reject invalid timezone offset and timestamp");
    char url[512];check(weatherUrl(url,sizeof(url),47838000,35140000)&&std::strstr(url,"forecast_hours=7")&&std::strstr(url,"timeformat=unixtime"),"bounded request URL");check(!weatherUrl(url,10,47838000,35140000)&&!weatherUrl(url,sizeof(url),90000001,0),"reject truncated URL and invalid latitude");check(weatherUrl(url,sizeof(url),-1,-180000000)&&std::strstr(url,"latitude=-0.000001&longitude=-180.000000"),"negative coordinates format");
    WeatherCache cache;check(!cache.view(0,utc,true,true).known,"cold cache unknown");check(cache.begin(1,10000)&&cache.accept(1,500,utc,s),"accepted sample");auto v=cache.view(500,utc,true,true);check(v.known&&v.fresh&&v.daily,"fresh sample");check(cache.view(600,utc,false,true).known&&!cache.view(600,utc,false,true).fresh,"offline retains stale weather");check(!cache.view(1800500,utc+1800,true,true).fresh,"monotonic TTL boundary");check(cache.view(1000,s.hours[0].utc,true,true).sample.count==5,"expired hours removed");check(cache.view(1000,utc,true,false).sample.count==0,"no forecast time without trusted clock");check(cache.begin(2,10000)&&cache.fail(2)&&!cache.view(1000,utc,true,true).fresh,"transport failure marks stale");check(cache.begin(3,10000)&&!cache.accept(3,10000,utc,s),"reject deadline response");check(cache.begin(4,20000),"new request");cache.locationChanged();check(!cache.accept(4,11000,utc,s)&&!cache.view(11000,utc,true,true).known,"reject response for old city");check(!cache.begin(4,20000),"reject reused request id");check(cache.begin(5,20000)&&cache.accept(5,12000,utc,s),"new location accepts fresh sample");check(!cache.view(13000,s.dayStart+86400,true,true).daily,"daily range expires at provider midnight");
    auto invalid=s;invalid.hours[0].utc=utc+3601;check(!validSample(invalid,utc),"reject forecast that skips next hour");
    invalid=s;invalid.low=8;check(!validSample(invalid,utc),"reject inverted daily range");
    invalid=s;invalid.utc=utc+301;check(!validSample(invalid,utc),"reject future current timestamp");
    check(!cache.accept(5,12001,utc,s),"duplicate completion rejected");
    HostSurface host;ScreenRenderer render(host);DisplayData d;d.timeValid=true;d.hour=10;d.minute=30;d.day=28;d.month=11;d.weekday=5;d.alert={State::Clear,true,false,false};v=cache.view(12000,utc,true,true);render.render(d,v,"Запоріжжя",Screen::Weather,false,localHour);host.save(dir,"weather-day.ppm");check(host.writes>57600,"weather page rendered");unsigned weatherMark=0;for(int y=0;y<40;++y)for(int x=0;x<40;++x)weatherMark+=host.pixels[y*240+x]==display::collegeGold;check(weatherMark>=20,"weather screen carries the college mark in its header");host.writes=0;render.render(d,v,"Запоріжжя",Screen::Weather,false,localHour);check(host.writes==0,"identical weather frame zero writes");
    auto dayPixels=host.pixels;render.render(d,v,"Запоріжжя",Screen::Weather,true,localHour);host.save(dir,"weather-night.ppm");check(host.pixels!=dayPixels,"night palette differs");render.render(d,v,"Запоріжжя",Screen::Weather,false,localHour);check(host.pixels==dayPixels,"night to day pixel parity");
    auto stale=v;stale.fresh=false;d.alert={State::Unknown,false,false,false};render.render(d,stale,"Запоріжжя",Screen::Weather,false,localHour);host.save(dir,"weather-stale.ppm");check(host.pixels!=dayPixels,"stale and unknown state rendered");
    d.alert={State::Active,true,true,true};render.render(d,v,"Запоріжжя",Screen::Weather,true,localHour);HostSurface ref;DisplayRenderer clock(ref);clock.render(d,true);check(host.pixels==ref.pixels,"alert preempts weather even at night");host.save(dir,"weather-alert.ppm");host.writes=0;render.render(d,v,"Запоріжжя",Screen::Weather,true,localHour);check(host.writes==0,"unchanged warning frame zero writes");
    d.alert={State::Clear,true,false,false};render.render(d,v,"Запоріжжя",Screen::Weather,false,localHour);check(host.pixels==dayPixels,"confirmed clear restores weather");check(std::count(host.pixels.begin(),host.pixels.begin()+display::headerRuleY*240,display::safeGreen)>0,"weather header uses green for confirmed no-alert state");render.render(d,v,"Запоріжжя",Screen::Clock,false,localHour);d.weatherKnown=true;d.weatherFresh=true;d.temperature=5;d.icon=weatherIcon(v.sample.sky,v.sample.day);clock.invalidate();clock.render(d,false);check(host.pixels==ref.pixels,"clock receives same cache sample");
    WeatherView empty;render.render(d,empty,"Запоріжжя",Screen::Weather,false,localHour);host.save(dir,"weather-empty.ppm");check(host.pixels!=dayPixels,"unavailable state distinct");
    auto extreme=v;extreme.sample.temperature=-100;extreme.sample.feels=-100;extreme.sample.low=-100;extreme.sample.high=100;extreme.sample.hours[0].temperature=-100;extreme.sample.hours[0].precipitation=100;render.render(d,extreme,"Дуже довга назва населеного пункту для перевірки",Screen::Weather,false,nullptr);host.save(dir,"weather-extreme.ppm");check(host.writes>0,"long city and extreme numeric values stay in panel bounds");
    std::cout<<"MEASURE: WeatherSample "<<sizeof(WeatherSample)<<" bytes; WeatherCache "<<sizeof(WeatherCache)<<" bytes; ScreenRenderer "<<sizeof(ScreenRenderer)<<" bytes; added glyph data "<<sizeof(kWeatherPixels)+sizeof(kWeatherGlyphs)<<" bytes (native alignment)\n";
    auto shortForecast=v;shortForecast.sample.count=1;render.render(d,shortForecast,"Запоріжжя",Screen::Weather,false,localHour);host.save(dir,"weather-one-hour.ppm");
    HostSurface singleRef;ScreenRenderer single(singleRef);single.render(d,shortForecast,"Запоріжжя",Screen::Weather,false,localHour);check(host.pixels==singleRef.pixels,"single forecast recenters without stale pixels");
    shortForecast.sample.hours[0].sky=Condition::Unknown;render.render(d,shortForecast,"Запоріжжя",Screen::Weather,false,localHour);check(host.pixels!=singleRef.pixels,"unknown forecast icon is not a cloud");
    // Status-only changes must preserve every pixel below the header strip.
    render.render(d,v,"Запоріжжя",Screen::Weather,false,localHour);
    const auto freshFrame=host.pixels;host.writes=0;
    auto old=v;old.fresh=false;d.alert={State::Unknown,false,false,false};
    render.render(d,old,"Запоріжжя",Screen::Weather,false,localHour);
    const unsigned footerWrites=host.writes;
    const bool topUnchanged=std::equal(host.pixels.begin()+display::weatherStatusStripBottom*240,host.pixels.end(),freshFrame.begin()+display::weatherStatusStripBottom*240);
    if(footerWrites>=30000||!topUnchanged){int firstDiff=-1;for(int i=display::weatherStatusStripBottom*240;i<240*240;++i)if(host.pixels[i]!=freshFrame[i]){firstDiff=i/240;break;}std::cerr<<"Weather footer diagnostic: writes="<<footerWrites<<" firstDiffY="<<firstDiff<<'\n';}
    check(footerWrites<30000&&topUnchanged,"status-only update stays within the header strip");
    HostSurface statusRef;ScreenRenderer statusRenderer(statusRef);statusRenderer.render(d,old,"Запоріжжя",Screen::Weather,false,localHour);
    check(host.pixels==statusRef.pixels,"partial footer matches full render");
    d.alert={State::Clear,true,false,false};render.render(d,v,"Запоріжжя",Screen::Weather,false,localHour);check(host.pixels==freshFrame,"fresh status restores exact frame");
    std::cout<<"MEASURE: footer-only pixel writes "<<footerWrites<<'\n';
    // Each condition and day/night symbol renders within bounds and is distinguishable.
    const Condition conditions[]={Condition::Clear,Condition::PartlyCloudy,Condition::Cloudy,Condition::Fog,Condition::Drizzle,Condition::Rain,Condition::Snow,Condition::Thunder,Condition::Unknown};
    std::array<std::array<Pixel,24*24>,18> icons{};unsigned index=0;
    for(bool daylight:{true,false})for(auto sky:conditions){
        auto sample=v;sample.sample.count=1;sample.sample.hours[0].sky=sky;sample.sample.hours[0].day=daylight;
        render.render(d,sample,"Запоріжжя",Screen::Weather,false,localHour);
        for(int y=0;y<24;++y)for(int x=0;x<24;++x)icons[index][y*24+x]=host.pixels[(display::weatherIconY-12+y)*240+91+x];
        ++index;
    }
    bool distinct=true;for(unsigned i=0;i<9;++i)for(unsigned j=i+1;j<9;++j)if(icons[i]==icons[j]){distinct=false;std::cerr<<"Duplicate daylight forecast icon samples: "<<i<<','<<j<<'\n';}
    check(distinct,"all nine daylight forecast states distinct");
    check(icons[0]!=icons[9]&&icons[1]!=icons[10],"clear and partly cloudy use distinct night symbols");
    auto conditionsFrame=v;conditionsFrame.sample.sky=Condition::Rain;
    for(unsigned i=0;i<5;++i)conditionsFrame.sample.hours[i].sky=conditions[i+3];
    render.render(d,conditionsFrame,"Запоріжжя",Screen::Weather,false,localHour);host.save(dir,"weather-rain.ppm");
    conditionsFrame.sample.sky=Condition::Snow;conditionsFrame.sample.temperature=-2;conditionsFrame.sample.feels=-5;conditionsFrame.sample.low=-6;conditionsFrame.sample.high=0;conditionsFrame.sample.day=false;for(unsigned i=0;i<5;++i){conditionsFrame.sample.hours[i].day=false;conditionsFrame.sample.hours[i].utc+=9*3600;conditionsFrame.sample.hours[i].sky=conditions[i];conditionsFrame.sample.hours[i].temperature=-2-int(i);}
    render.render(d,conditionsFrame,"Запоріжжя",Screen::Weather,false,localHour);host.save(dir,"weather-after-dark.ppm");
    conditionsFrame.sample.sky=Condition::Snow;conditionsFrame.sample.day=true;for(unsigned i=0;i<5;++i){conditionsFrame.sample.hours[i].day=true;conditionsFrame.sample.hours[i].utc-=9*3600;}render.render(d,conditionsFrame,"Запоріжжя",Screen::Weather,false,localHour);host.save(dir,"weather-snow.ppm");
    // The same condition mapping is consumed by both information faces.
    using I=DisplayData::WeatherIcon;
    const I expectedDay[]={I::Sun,I::PartlyDay,I::Cloud,I::Fog,I::Drizzle,I::Rain,I::Snow,I::Thunder,I::Unknown};
    const I expectedNight[]={I::Moon,I::PartlyNight,I::Cloud,I::Fog,I::Drizzle,I::Rain,I::Snow,I::Thunder,I::Unknown};
    bool mapped=true;
    for(unsigned i=0;i<9;++i)mapped=mapped&&weatherIcon(conditions[i],true)==expectedDay[i]&&weatherIcon(conditions[i],false)==expectedNight[i];
    check(mapped,"all condition/day combinations map to shared symbols");
    auto skyFrame=v;skyFrame.sample.sky=Condition::Clear;skyFrame.sample.day=true;
    render.render(d,skyFrame,"Запоріжжя",Screen::Weather,false,localHour);
    host.save(dir,"weather-clear.ppm");const auto clearSky=host.pixels;
    skyFrame.sample.sky=Condition::PartlyCloudy;render.render(d,skyFrame,"Запоріжжя",Screen::Weather,false,localHour);
    const auto cloudSky=host.pixels;
    // The flat brand canvas does not depend on the sky condition; only the icon and text change.
    bool sameCanvas=true;
    for(int y=70;y<84;++y)for(int x=0;x<240;++x)sameCanvas=sameCanvas&&cloudSky[y*240+x]==clearSky[y*240+x];
    check(sameCanvas,"weather canvas is one brand gradient independent of the condition");
    check(cloudSky[2*240+2]!=cloudSky[237*240+2]&&(cloudSky[237*240+2]>>11)==0,"weather canvas is a navy gradient without red");
    skyFrame.sample.day=false;for(unsigned i=0;i<skyFrame.sample.count;++i){skyFrame.sample.hours[i].day=false;skyFrame.sample.hours[i].utc+=9*3600;}render.render(d,skyFrame,"Запоріжжя",Screen::Weather,false,localHour);host.save(dir,"weather-partly-night.ppm");
    render.render(d,skyFrame,"Запоріжжя",Screen::Clock,false,localHour);host.save(dir,"clock-partly-night.ppm");
    auto expectedClock=d;expectedClock.weatherKnown=skyFrame.known;expectedClock.weatherFresh=skyFrame.fresh;
    expectedClock.temperature=skyFrame.sample.temperature;expectedClock.icon=I::PartlyNight;
    clock.invalidate();clock.render(expectedClock,false);
    check(host.pixels==ref.pixels,"clock face uses the shared night condition symbol");
    render.render(d,skyFrame,"Запоріжжя",Screen::Weather,true,localHour);
    check(host.pixels[40*240+10]==display::black&&host.pixels[40*240+230]==display::black,"device night mode suppresses atmospheric texture");
    // Alert preemption from a textured weather face must remain exact.
    d.alert={State::Active,true,true,true,State::Active,ThreatLevel::Yellow};
    render.render(d,skyFrame,"Запоріжжя",Screen::Weather,false,localHour);clock.invalidate();clock.render(d,false);
    check(host.pixels==ref.pixels,"yellow warning completely replaces textured face");
    // All selectable faces retain warning priority and exact restoration after a clear.
    DisplayData face;face.timeValid=true;face.hour=9;face.minute=41;face.day=4;face.month=12;face.weekday=4;face.alert={State::Unknown,false,false,false};
    auto sampleFace=v;sampleFace.known=true;sampleFace.fresh=true;sampleFace.sample.temperature=5;sampleFace.sample.sky=Condition::PartlyCloudy;sampleFace.sample.day=true;
    {
        HostSurface target;ScreenRenderer brand(target);brand.render(face,sampleFace,"Запоріжжя",Screen::CollegeLogo,false,localHour);
        check(target.pixels.front()==display::collegeNavy&&std::find(target.pixels.begin(),target.pixels.end(),display::collegeGold)!=target.pixels.end(),"college identity screen uses the source palette and logo mask");
        int minX=240,minY=240,maxX=-1,maxY=-1;
        for(int i=0;i<145*240;++i)if(target.pixels[i]==display::collegeGold){const int x=i%240,y=i/240;minX=std::min(minX,x);minY=std::min(minY,y);maxX=std::max(maxX,x);maxY=std::max(maxY,y);}
        check(maxX-minX+1>=90&&maxY-minY+1>=90,"college identity shows the vector mark at 100 pixels above the name");
        unsigned nameGold=0;for(int i=190*240;i<218*240;++i)nameGold+=target.pixels[i]==display::collegeGold;check(nameGold>=100,"college identity prints the institution name with a gold last line");
        {   // The whole identity block (mark plus name) is optically centered on the panel.
            int top=240,bottom=-1,left=240,right=-1;
            for(int i=0;i<240*240;++i)if(target.pixels[i]!=display::collegeNavy){const int x=i%240,y=i/240;top=std::min(top,y);bottom=std::max(bottom,y);left=std::min(left,x);right=std::max(right,x);}
            check(std::abs(left-(239-right))<=2,"college identity is horizontally centered");
            check(std::abs(top-(239-bottom))<=3,"college identity is vertically centered");
        }
        target.save(dir,"college-logo.ppm");target.writes=0;brand.render(face,sampleFace,"Запоріжжя",Screen::CollegeLogo,false,localHour);check(target.writes==0,"unchanged college logo page writes zero pixels");
        auto warning=face;warning.alert={State::Active,true,true,true,State::Active,ThreatLevel::Red};brand.render(warning,sampleFace,"Запоріжжя",Screen::CollegeLogo,false,localHour);
        check(target.pixels[100*240]==display::black&&std::find(target.pixels.begin(),target.pixels.end(),display::collegeNavy)==target.pixels.end(),"warning replaces the full-screen college logo");
        check(std::find(target.pixels.begin(),target.pixels.end(),display::collegeGold)!=target.pixels.end(),"warning keeps only the small college mark");target.save(dir,"alert-logo-mark.ppm");
        brand.render(face,sampleFace,"Запоріжжя",Screen::CollegeLogo,false,localHour);check(target.pixels.front()==display::collegeNavy,"college identity returns after confirmed clear");
    }
    {// The Modular clock card: the college mark must not touch any digit of the widest time.
     auto glyph=[](uint16_t cp){for(const auto& g:kFaceClockGlyphs)if(g.code==cp)return g;return kFaceClockGlyphs[0];};
     const int digitsWidth=4*glyph('0').advance+glyph(':').advance;int top=0;for(char ch='0';ch<='9';++ch)top=std::min(top,int(glyph(ch).y));
     const int clockLeft=120-digitsWidth/2,clockTop=81+top;
     check(display::faceMarkX+display::faceMarkSide<=clockLeft||display::faceMarkY+display::faceMarkSide<=clockTop,"Modular college mark does not overlap the clock digits");
     check(display::faceMarkX>=8&&display::faceMarkY>=8&&display::faceMarkSide>=20,"Modular college mark stays inside its card and legible");}
    {// Boot splash: only the college mark on the brand canvas, drawn at the requested strength.
     HostSurface target;ScreenRenderer boot(target);
     auto goldPixels=[&](){unsigned n=0;for(auto p:target.pixels)n+=p==display::collegeGold;return n;};
     auto navyPixels=[&](){unsigned n=0;for(auto p:target.pixels)n+=p==display::collegeNavy;return n;};
     boot.render(face,sampleFace,"Запоріжжя",Screen::Boot,false,localHour,false,0);
     check(navyPixels()==240u*240u,"boot splash starts as an empty brand canvas");
     boot.render(face,sampleFace,"Запоріжжя",Screen::Boot,false,localHour,false,255);
     check(goldPixels()>1500&&navyPixels()<240u*240u,"boot splash shows the mark at full strength");
     int left=240,right=-1,top=240,bottom=-1;for(int y=0;y<240;++y)for(int x=0;x<240;++x)if(target.pixels[y*240+x]!=display::collegeNavy){left=std::min(left,x);right=std::max(right,x);top=std::min(top,y);bottom=std::max(bottom,y);}
     check(std::abs((left+right)-239)<=2&&std::abs((top+bottom)-239)<=2,"boot mark is centred on the screen");
     target.writes=0;boot.render(face,sampleFace,"Запоріжжя",Screen::Boot,false,localHour,false,255);check(target.writes==0,"an unchanged boot frame writes nothing");
     boot.render(face,sampleFace,"Запоріжжя",Screen::Boot,false,localHour,false,128);check(goldPixels()==0,"a dimmer level blends the mark towards the canvas");
     auto warning=face;warning.alert={State::Active,true,true,true,State::Active,ThreatLevel::Red};boot.render(warning,sampleFace,"Запоріжжя",Screen::Boot,false,localHour,false,255);
     HostSurface reference;ScreenRenderer clearBoot(reference);clearBoot.render(face,sampleFace,"Запоріжжя",Screen::Boot,false,localHour,false,255);
     check(target.pixels==reference.pixels,"boot mark remains visible during a standing warning");
     boot.render(warning,sampleFace,"Запоріжжя",Screen::Warning,false,localHour);
     check(target.pixels[100*240]==display::black,"warning renders after leaving the boot splash");}
    for(auto kind:{Screen::Analog,Screen::Modular})for(bool tint:{false,true}){
        HostSurface target;ScreenRenderer faces(target);faces.render(face,sampleFace,"Запоріжжя",kind,tint,localHour);unsigned faceMark=0;const Pixel markColor=tint?display::collegeNightGold:display::collegeGold;for(int y=0;y<40;++y)for(int x=0;x<40;++x)faceMark+=target.pixels[y*240+x]==markColor;check(faceMark>=20,"additional clock face carries the college mark");
        target.save(dir,kind==Screen::Analog?(tint?"analog-night.ppm":"analog-day.ppm"):(tint?"modular-night.ppm":"modular-day.ppm"));
        auto original=target.pixels;target.writes=0;faces.render(face,sampleFace,"Запоріжжя",kind,tint,localHour);check(target.writes==0,"unchanged additional face has zero writes");
        auto warning=face;warning.alert={State::Active,true,true,true};warning.alert.level=ThreatLevel::Yellow;
        faces.render(warning,sampleFace,"Запоріжжя",kind,tint,localHour);HostSurface expected;DisplayRenderer alert(expected);alert.render(warning,false);check(expected.pixels==target.pixels,"warning completely preempts additional face");
        faces.render(face,sampleFace,"Запоріжжя",kind,tint,localHour);check(target.pixels==original,"additional face returns pixel-exact after warning");
        auto clear=face;clear.alert={State::Clear,true,false,false};target.writes=0;faces.render(clear,sampleFace,"Запоріжжя",kind,tint,localHour);check(std::equal(original.begin(),original.begin()+214*240,target.pixels.begin())&&target.writes<16000,"additional face footer updates independently");check(std::count(target.pixels.begin()+214*240,target.pixels.end(),display::safeGreen)>0,"additional faces use green for confirmed no-alert state");
        auto next=face;next.minute=42;faces.render(next,sampleFace,"Запоріжжя",kind,tint,localHour);HostSurface clean;ScreenRenderer fresh(clean);fresh.render(next,sampleFace,"Запоріжжя",kind,tint,localHour);check(target.pixels==clean.pixels,"changed additional face equals fresh render");
        auto unknown=face;unknown.timeValid=false;WeatherView missing;faces.render(unknown,missing,"Запоріжжя",kind,tint,localHour);check(target.pixels!=original,"missing time is not a fabricated clock");
        target.save(dir,kind==Screen::Analog?(tint?"analog-night-unknown.ppm":"analog-unknown.ppm"):(tint?"modular-night-unknown.ppm":"modular-unknown.ppm"));
        if(kind==Screen::Modular){auto extremeFace=sampleFace;extremeFace.sample.temperature=-100;extremeFace.fresh=false;faces.render(face,extremeFace,"Запоріжжя",kind,tint,localHour);target.save(dir,tint?"modular-night-extreme.ppm":"modular-extreme.ppm");check(target.pixels!=original,"extreme stale modular weather is distinct");}
    }
    {
        HostSurface target;ScreenRenderer observance(target);auto silence=face;silence.hour=9;silence.minute=0;
        observance.render(silence,WeatherView{},"Запоріжжя",Screen::Silence,false,localHour);
        check(target.pixels.front()==display::collegeNavy&&std::find(target.pixels.begin(),target.pixels.end(),display::collegeGold)!=target.pixels.end(),"minute of silence uses the college palette and emblem");
        check(std::find(target.pixels.begin(),target.pixels.end(),display::foreground)!=target.pixels.end(),"minute of silence shows a clear time hierarchy");
        target.save(dir,"silence-day.ppm");target.writes=0;observance.render(silence,WeatherView{},"Запоріжжя",Screen::Silence,false,localHour);check(target.writes==0,"unchanged minute of silence card writes no pixels");
        auto warning=silence;warning.alert={State::Active,true,true,true,State::Active,ThreatLevel::Red};
        observance.render(warning,WeatherView{},"Запоріжжя",Screen::Silence,false,localHour,false);
        check(target.pixels[100*240]==display::black,"full warning preempts the minute of silence when required");
        observance.render(warning,WeatherView{},"Запоріжжя",Screen::Silence,false,localHour,true);
        check(target.pixels.front()==display::collegeNavy&&std::find(target.pixels.begin(),target.pixels.end(),display::alertPill)!=target.pixels.end(),"silence card keeps the current alert visibly pinned");
        target.save(dir,"silence-warning.ppm");
    }
    // The three modular cards have independent invalidation and exact full-frame parity.
    for(bool tint:{false,true}){
        HostSurface target;ScreenRenderer faces(target);
        auto current=face;auto sample=sampleFace;
        faces.render(current,sample,"Запоріжжя",Screen::Modular,tint,localHour);
        auto step=[&](int x,int y,int w,int h,const char* message){
            target.resetTrace();faces.render(current,sample,"Запоріжжя",Screen::Modular,tint,localHour);
            check(target.within(x,y,w,h),message);
            HostSurface clean;ScreenRenderer full(clean);full.render(current,sample,"Запоріжжя",Screen::Modular,tint,localHour);
            check(target.pixels==clean.pixels,"dirty module equals full-frame render");
            std::cout<<"MEASURE: "<<message<<" writes="<<target.writes<<" night="<<tint<<'\n';
        };
        current.minute=42;step(8,8,224,99,"modular minute only");
        sample.sample.temperature=-100;sample.fresh=false;step(8,114,109,96,"modular weather only");
        current.day=5;current.weekday=5;step(123,114,109,96,"modular date only");
        sample=WeatherView{};step(8,114,109,96,"modular weather unavailable only");
        current.timeValid=false;target.resetTrace();faces.render(current,sample,"Запоріжжя",Screen::Modular,tint,localHour);
        HostSurface clean;ScreenRenderer full(clean);full.render(current,sample,"Запоріжжя",Screen::Modular,tint,localHour);
        check(target.pixels==clean.pixels,"time validity invalidates both time and calendar");
        current.timeValid=true;faces.render(current,sample,"Запоріжжя",Screen::Analog,tint,localHour);
        current.day=6;target.resetTrace();faces.render(current,sample,"Запоріжжя",Screen::Analog,tint,localHour);
        check(target.writes==0,"analog ignores date-only changes");
    }
    std::cout<<checks<<" weather checks passed\n";
}
