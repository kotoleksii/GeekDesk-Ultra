#pragma once
#include <cstdint>
#include <cstdio>
#include <cmath>
#include <cstring>
namespace geekdesk {
constexpr unsigned kForecastHours=6;
enum class Condition:uint8_t { Clear, PartlyCloudy, Cloudy, Fog, Drizzle, Rain, Snow, Thunder, Unknown };
inline bool localWeatherHour(uint64_t utc,int32_t utcOffset,uint8_t& hour){
    if(utc<1577836800ULL||utc>=4102444800ULL||utcOffset < -43200||utcOffset > 50400)return false;
    const int64_t localSeconds=int64_t(utc)+int64_t(utcOffset);
    if(localSeconds<0)return false;
    hour=uint8_t((uint64_t(localSeconds)%86400)/3600);return true;
}
inline Condition condition(int code) {
    switch(code){case 0:return Condition::Clear;case 1:case 2:return Condition::PartlyCloudy;case 3:return Condition::Cloudy;case 45:case 48:return Condition::Fog;case 51:case 53:case 55:case 56:case 57:return Condition::Drizzle;case 61:case 63:case 65:case 66:case 67:case 80:case 81:case 82:return Condition::Rain;case 71:case 73:case 75:case 77:case 85:case 86:return Condition::Snow;case 95:case 96:case 99:return Condition::Thunder;default:return Condition::Unknown;}
}
inline const char* conditionLabel(Condition c){switch(c){case Condition::Clear:return "Ясно";case Condition::PartlyCloudy:return "Мінлива хмарність";case Condition::Cloudy:return "Хмарно";case Condition::Fog:return "Туман";case Condition::Drizzle:return "Мряка";case Condition::Rain:return "Дощ";case Condition::Snow:return "Сніг";case Condition::Thunder:return "Гроза";default:return "Умови невідомі";}}
struct HourWeather { uint64_t utc=0; int16_t temperature=0; Condition sky=Condition::Unknown; int8_t precipitation=-1; bool day=false; };
struct WeatherSample {
    uint64_t utc=0, dayStart=0;
    int32_t utcOffset=0;
    int16_t temperature=0, feels=0, low=0, high=0;
    Condition sky=Condition::Unknown;
    bool day=false;
    uint8_t count=0;
    HourWeather hours[kForecastHours];
};
inline bool validTemp(int t){return t>=-100&&t<=100;}
inline bool validSample(const WeatherSample& s,uint64_t now){
    if(now<1577836800ULL||now>=4102444800ULL||s.utc>now+300||s.utc+3600<now||s.utc<1577836800ULL||s.utc>=4102444800ULL||s.dayStart<1577836800ULL-86400||s.dayStart>s.utc||s.utc-s.dayStart>=86400||s.utcOffset < -43200||s.utcOffset > 50400||((int64_t(s.dayStart)+s.utcOffset)%86400)!=0||!validTemp(s.temperature)||!validTemp(s.feels)||!validTemp(s.low)||!validTemp(s.high)||s.low>s.high||s.sky==Condition::Unknown||s.count<1||s.count>kForecastHours)return false;
    for(unsigned i=0;i<s.count;++i){const auto& h=s.hours[i];if(h.utc<=now||h.utc>now+7*3600||(!i&&h.utc>now+3600)||!validTemp(h.temperature)||h.sky==Condition::Unknown||h.precipitation<-1||h.precipitation>100||(i&&h.utc!=s.hours[i-1].utc+3600))return false;}
    return true;
}
struct WeatherView { bool known=false,fresh=false,daily=false; WeatherSample sample; };
class WeatherCache {
public:
    // Request IDs are monotonically increasing, supplied by the scheduler.
    bool begin(uint64_t id,uint64_t deadline){if(!id||id<=lastId_||pending_||!deadline)return false;lastId_=pending_=id;deadline_=deadline;return true;}
    void disconnected(){failed_=true;pending_=0;}
    void locationChanged(){pending_=0;known_=false;failed_=false;sample_=WeatherSample();}
    bool fail(uint64_t id){if(!id||pending_!=id)return false;pending_=0;failed_=true;return true;}
    bool accept(uint64_t id,uint64_t mono,uint64_t utc,const WeatherSample& s){if(!id||pending_!=id)return false;pending_=0;if(mono>=deadline_||!validSample(s,utc)||(known_&&s.utc<sample_.utc)){failed_=true;return false;}sample_=s;received_=mono;known_=true;failed_=false;return true;}
    WeatherView view(uint64_t mono,uint64_t utc,bool online,bool timeValid)const{
        WeatherView v;v.known=known_;if(!known_)return v;v.sample=sample_;
        v.fresh=online&&timeValid&&!failed_&&mono>=received_&&mono-received_<1800000&&utc>=sample_.utc&&utc-sample_.utc<3600;
        v.daily=timeValid&&utc>=sample_.dayStart&&utc-sample_.dayStart<86400;
        unsigned n=0; if(timeValid)for(unsigned i=0;i<sample_.count;++i)if(sample_.hours[i].utc>utc)v.sample.hours[n++]=sample_.hours[i];v.sample.count=n;
        return v;
    }
private:
    WeatherSample sample_;uint64_t lastId_=0,pending_=0,deadline_=0,received_=0;bool known_=false,failed_=false;
};
// Use integer microdegrees to avoid locale-dependent decimal formatting.
inline bool weatherUrl(char* out,size_t cap,int32_t lat,int32_t lon){
    if(!out||!cap||lat<-90000000||lat>90000000||lon<-180000000||lon>180000000)return false;
    auto absLat=unsigned(lat<0?-lat:lat),absLon=unsigned(lon<0?-lon:lon);
    int n=std::snprintf(out,cap,"https://api.open-meteo.com/v1/forecast?latitude=%s%u.%06u&longitude=%s%u.%06u&current=temperature_2m,apparent_temperature,weather_code,is_day&hourly=temperature_2m,weather_code,is_day,precipitation_probability&daily=temperature_2m_min,temperature_2m_max&forecast_hours=7&forecast_days=1&timezone=auto&timeformat=unixtime&temperature_unit=celsius",lat<0?"-":"",absLat/1000000,absLat%1000000,lon<0?"-":"",absLon/1000000,absLon%1000000);
    return n>=0&&size_t(n)<cap;
}
} // namespace geekdesk
