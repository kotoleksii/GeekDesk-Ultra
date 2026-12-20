#pragma once
#include "OpenMeteoDecode.h"
#ifdef ARDUINO_ARCH_ESP8266
#include <ArduinoJson.h>
namespace geekdesk {
// ArduinoJson 6 adapter. The caller owns bounded input, transport and TLS verification.
struct ArduinoWeatherNode {
    JsonVariantConst v;
    ArduinoWeatherNode get(const char* key)const{return {v[key]};}
    ArduinoWeatherNode at(unsigned i)const{return {v[i]};}
    unsigned size()const{return v.is<JsonArrayConst>()?v.size():0;}
    bool number(double& d)const{if(v.is<bool>()||!v.is<double>())return false;d=v.as<double>();return true;}
    bool textEquals(const char* s)const{const char* x=v.as<const char*>();return x&&std::strcmp(x,s)==0;}
    bool isNull()const{return v.isNull();}
};
// No insecure fallback. Input must already be complete, HTTP 200, identity-encoded,
// from the requested coordinates and validated TLS connection. Mutable input enables zero-copy.
inline bool decodeWeatherBody(char* body,size_t size,uint64_t now,WeatherSample& out){
    if(!body||!size||size>4096)return false;
    DynamicJsonDocument doc(4096);
    if(deserializeJson(doc,body,size,DeserializationOption::NestingLimit(6)))return false;
    return decodeOpenMeteo(ArduinoWeatherNode{doc.as<JsonVariantConst>()},now,out);
}
} // namespace geekdesk
#endif
