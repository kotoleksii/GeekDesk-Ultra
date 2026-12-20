#include "geekdesk/SettingsCore.h"
#include <cstdlib>
#include <cstring>
using namespace geekdesk;
int main(int argc,char**v){if(argc!=15)return 2;Settings s;if(std::strlen(v[1])>=sizeof(s.city))return 1;std::strcpy(s.city,v[1]);s.latitude=std::strtol(v[2],nullptr,10);s.longitude=std::strtol(v[3],nullptr,10);s.territory=std::strtol(v[4],nullptr,10);s.dayBrightness=std::strtol(v[5],nullptr,10);s.nightBrightness=std::strtol(v[6],nullptr,10);s.nightEnabled=std::strcmp(v[7],"1")==0;s.nightStart=std::strtol(v[8],nullptr,10);s.nightEnd=std::strtol(v[9],nullptr,10);s.rotate=std::strcmp(v[10],"1")==0;s.rotationSeconds=std::strtol(v[11],nullptr,10);s.face=static_cast<Face>(std::strtol(v[12],nullptr,10));s.nightFace=static_cast<Face>(std::strtol(v[13],nullptr,10));s.rotationSet=std::strtol(v[14],nullptr,10);return validSettings(s)?0:1;}
