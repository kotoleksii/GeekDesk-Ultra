#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "OtaPolicy.h"
namespace geekdesk { namespace recovery {
constexpr size_t kHeaderMax=768, kBodyMax=97;
constexpr uint32_t kTrialMs=20000, kRequestMs=3000, kIdleMs=800;
inline bool expired(uint32_t now,uint32_t start,uint32_t duration){return uint32_t(now-start)>=duration;}
inline bool validKey(const char* s){if(!s||strlen(s)!=32)return false;for(size_t i=0;i<32;++i)if(!((s[i]>='0'&&s[i]<='9')||(s[i]>='a'&&s[i]<='f')))return false;return true;}
inline bool sameKey(const char* a,const char* b){if(!validKey(a)||!validKey(b))return false;unsigned diff=0;for(size_t i=0;i<32;++i)diff|=unsigned(a[i]^b[i]);return diff==0;}
inline bool canStart(bool privateProfile,bool approved,uint32_t real,uint32_t configured){return privateProfile&&!approved&&real==4194304u&&configured==4194304u;}
enum class Route { Invalid, Status, Trial, OtaVerify, OtaStage, OtaActivate, OtaAbort };
struct Request { Route route=Route::Invalid; size_t length=0; };
inline char lower(char c){return c>='A'&&c<='Z'?char(c+32):c;}
inline bool iequal(const char* a,const char* b){while(*a&&*b&&lower(*a)==lower(*b)){++a;++b;}return !*a&&!*b;}
inline char* endLine(char* p,char* end){while(end-p>=2){if(p[0]=='\r'&&p[1]=='\n')return p;++p;}return nullptr;}
inline bool length(const char* s,size_t& n){if(!*s)return false;n=0;for(;*s;++s){if(*s<'0'||*s>'9')return false;const size_t digit=size_t(*s-'0');if(n>(ota::kBodyMax-digit)/10)return false;n=n*10+digit;}return true;}
// Strict, destructive parser; caller wipes the entire input on every exit.
inline Request parse(char* raw,size_t size,const char* key){
    Request bad,req;
    if(!raw||size<4||size>kHeaderMax||memcmp(raw+size-4,"\r\n\r\n",4)||!validKey(key))return bad;
    for(size_t i=0;i<size;++i){unsigned char c=static_cast<unsigned char>(raw[i]);if((c<32&&c!='\r'&&c!='\n')||c>126)return bad;if(c=='\r'&&(i+1>=size||raw[i+1]!='\n'))return bad;if(c=='\n'&&(!i||raw[i-1]!='\r'))return bad;}
    char* end=raw+size;char* line=raw;char* next=endLine(line,end);if(!next)return bad;*next=0;
    if(!strcmp(line,"GET /status HTTP/1.1"))req.route=Route::Status;else if(!strcmp(line,"POST /wifi-trial HTTP/1.1"))req.route=Route::Trial;else if(!strcmp(line,"POST /ota-verify HTTP/1.1"))req.route=Route::OtaVerify;else if(!strcmp(line,"POST /ota-stage HTTP/1.1"))req.route=Route::OtaStage;else if(!strcmp(line,"POST /ota-activate HTTP/1.1"))req.route=Route::OtaActivate;else if(!strcmp(line,"POST /ota-abort HTTP/1.1"))req.route=Route::OtaAbort;else return bad;
    bool host=false,auth=false,hasLen=false,type=false;
    line=next+2;
    for(;;){next=endLine(line,end);if(!next)return bad;if(next==line){if(next+2!=end)return bad;break;}*next=0;
        char* colon=strchr(line,':');if(!colon||colon==line)return bad;
        for(char* p=line;p<colon;++p){char c=lower(*p);if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-'))return bad;}
        *colon=0;char* val=colon+1;while(*val==' ')++val;
        if(iequal(line,"Host")){if(host||strcmp(val,"192.168.4.1"))return bad;host=true;}
        else if(iequal(line,"X-GeekDesk-Recovery")){if(auth||!sameKey(val,key))return bad;auth=true;}
        else if(iequal(line,"Content-Length")){if(hasLen||!length(val,req.length))return bad;hasLen=true;}
        else if(iequal(line,"Content-Type")){if(type||strcmp(val,"application/octet-stream"))return bad;type=true;}
        else if(iequal(line,"Transfer-Encoding")||iequal(line,"Content-Encoding")||iequal(line,"Expect")||iequal(line,"Origin")||iequal(line,"Cookie"))return bad;
        line=next+2;
    }
    if(!host||!auth)return bad;
    if(req.route==Route::Status)return (!hasLen||!req.length)&&!type?req:bad;
    if(req.route==Route::OtaActivate||req.route==Route::OtaAbort)return hasLen&&type&&req.length==1?req:bad;
    if(req.route==Route::OtaVerify||req.route==Route::OtaStage)return hasLen&&type&&req.length>=ota::kPrefix+8&&req.length<=ota::kBodyMax?req:bad;
    return hasLen&&type&&req.length>=11&&req.length<=kBodyMax?req:bad;
}
struct Credentials {char ssid[33];char password[64];};
// Binary framing: SSID length, password length, then bytes. WPA passphrase only.
inline bool decode(const uint8_t* p,size_t n,Credentials& out){
    if(!p||n<2||n>kBodyMax)return false;
    size_t s=p[0],w=p[1];if(s<1||s>32||w<8||w>63||n!=2+s+w)return false;
    for(size_t i=0;i<s;++i)if(p[2+i]<32||p[2+i]==127)return false;
    for(size_t i=0;i<w;++i)if(p[2+s+i]<32||p[2+s+i]>126)return false;
    memcpy(out.ssid,p+2,s);out.ssid[s]=0;memcpy(out.password,p+2+s,w);out.password[w]=0;return true;
}
enum class TrialResult { None, Pending, Connected, TimedOut, RadioError };
inline TrialResult observe(bool connected,bool hasIp,uint32_t now,uint32_t started){if(expired(now,started,kTrialMs))return TrialResult::TimedOut;return connected&&hasIp?TrialResult::Connected:TrialResult::Pending;}
inline const char* resultName(TrialResult r){switch(r){case TrialResult::Pending:return "PENDING";case TrialResult::Connected:return "CONNECTED";case TrialResult::TimedOut:return "TIMED_OUT";case TrialResult::RadioError:return "RADIO_ERROR";default:return "NOT_RUN";}}
}}
