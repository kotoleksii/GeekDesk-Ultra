#pragma once
#include "WeatherCore.h"
namespace geekdesk {
// Node contract: get(key), at(index), size() (arrays only), number(double&), textEquals().
// The same schema decoder is exercised using json-c on the host and ArduinoJson on target.
template<class N> bool weatherNumber(N n,double& v){return n.number(v)&&std::isfinite(v);}
template<class N> bool weatherInteger(N n,int64_t& v,int64_t lo,int64_t hi){double d;if(!weatherNumber(n,d)||d<lo||d>hi||std::floor(d)!=d)return false;v=int64_t(d);return true;}
template<class N> bool weatherTemperature(N n,int16_t& v){double d;if(!weatherNumber(n,d)||d<-100||d>100)return false;v=int16_t(std::round(d));return true;}
template<class N> bool weatherCode(N n,Condition& v){int64_t k;if(!weatherInteger(n,k,0,99))return false;v=condition(int(k));return v!=Condition::Unknown;}
template<class N> bool weatherDay(N n,bool& v){int64_t k;if(!weatherInteger(n,k,0,1))return false;v=k==1;return true;}
template<class N> bool decodeOpenMeteo(N root,uint64_t utcNow,WeatherSample& out){
    WeatherSample s;int64_t epoch,offset;auto c=root.get("current"),h=root.get("hourly"),d=root.get("daily"),cu=root.get("current_units"),hu=root.get("hourly_units"),du=root.get("daily_units");
    if(!cu.get("temperature_2m").textEquals("°C")||!cu.get("apparent_temperature").textEquals("°C")||!hu.get("temperature_2m").textEquals("°C")||!du.get("temperature_2m_min").textEquals("°C")||!du.get("temperature_2m_max").textEquals("°C")||!hu.get("precipitation_probability").textEquals("%")||!cu.get("time").textEquals("unixtime")||!hu.get("time").textEquals("unixtime")||!du.get("time").textEquals("unixtime"))return false;
    if(!weatherInteger(root.get("utc_offset_seconds"),offset,-43200,50400)||!weatherInteger(c.get("time"),epoch,1577836800,4102444799LL))return false;
    s.utcOffset=int32_t(offset);s.utc=uint64_t(epoch);
    if(!weatherTemperature(c.get("temperature_2m"),s.temperature)||!weatherTemperature(c.get("apparent_temperature"),s.feels)||!weatherCode(c.get("weather_code"),s.sky)||!weatherDay(c.get("is_day"),s.day))return false;
    if(d.get("time").size()!=1||d.get("temperature_2m_min").size()!=1||d.get("temperature_2m_max").size()!=1||!weatherInteger(d.get("time").at(0),epoch,1577750400,4102444799LL)||!weatherTemperature(d.get("temperature_2m_min").at(0),s.low)||!weatherTemperature(d.get("temperature_2m_max").at(0),s.high))return false;
    s.dayStart=uint64_t(epoch);
    auto times=h.get("time"),temps=h.get("temperature_2m"),codes=h.get("weather_code"),days=h.get("is_day"),pop=h.get("precipitation_probability");unsigned n=times.size();
    if(n!=7||temps.size()!=n||codes.size()!=n||days.size()!=n||pop.size()!=n)return false;
    uint64_t previous=0;
    for(unsigned i=0;i<n;++i){HourWeather v;int64_t p;if(!weatherInteger(times.at(i),epoch,1577836800,4102444799LL))return false;v.utc=uint64_t(epoch);if(i&&v.utc!=previous+3600)return false;previous=v.utc;
        if(v.utc<=utcNow)continue;
        if(s.count==kForecastHours)break;
        if(!weatherTemperature(temps.at(i),v.temperature)||!weatherCode(codes.at(i),v.sky)||!weatherDay(days.at(i),v.day))return false;
        if(weatherInteger(pop.at(i),p,0,100))v.precipitation=int8_t(p);else if(!pop.at(i).isNull())return false;
        s.hours[s.count++]=v;
    }
    if(!validSample(s,utcNow))return false;
    out=s;return true;
}
} // namespace geekdesk
