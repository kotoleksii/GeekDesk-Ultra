#pragma once
#include "RecoveryLocal.h"
#include "RecoveryPolicy.h"
#include "BootHealth.h"
#include "OtaBearSSL.h"
#if GD_RECOVERY_PRIVATE
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <cstdio>
#include "SensitiveBytes.h"
#if defined(GD_OTA_WRITE_ENABLED) && GD_OTA_WRITE_ENABLED == 1
#if !GD_OTA_VERIFY || !defined(GD_RECOVERY_UNIFIED) || !GD_RECOVERY_UNIFIED
#error "Recovery OTA writer requires private Unified release authority"
#endif
#include "OtaStageEsp.h"
#endif
namespace geekdesk { namespace recovery {
#if defined(GD_RECOVERY_UNIFIED) && GD_RECOVERY_UNIFIED
constexpr uint8_t kImageRole=2;
constexpr char kRecoveryMode[]="UNIFIED_RECOVERY";
#else
constexpr uint8_t kImageRole=1;
constexpr char kRecoveryMode[]="RECOVERY_ONLY";
#endif
// Shared recovery service: no filesystem, GPIO, service tokens or update operations.
class Core {
    struct RtcStore {
        bool read(boot::Record& r){uint32_t words[5]{};if(!ESP.rtcUserMemoryRead(boot::kRtcOffset,words,sizeof words))return false;r=boot::Record{words[0],words[1],words[2],words[3],words[4]};return true;}
        bool write(const boot::Record& r){uint32_t words[]={r.magic,r.attempts,r.confirmed,r.safe,r.crc};return ESP.rtcUserMemoryWrite(boot::kRtcOffset,words,sizeof words);}
    } rtc_;
    boot::Health health_;
    WiFiServer server_{80};
    bool serving_=false,trying_=false,bootStarted_=false;
    TrialResult result_=TrialResult::None;
#if defined(GD_OTA_WRITE_ENABLED) && GD_OTA_WRITE_ENABLED == 1
    ota::EspStageBackend otaBackend_;
    ota::StageBuffer otaBuffer_;
    ota::Stage<ota::EspStageBackend,ota::Crypto> otaStage_{otaBackend_,otaBuffer_};
#endif
    uint32_t started_=0,lastRetry_=0;
    bool accessPoint(){
        server_.stop();serving_=false;
        WiFi.persistent(false);WiFi.setAutoReconnect(false);
        WiFi.disconnect(true);WiFi.mode(WIFI_OFF);
        if(!WiFi.mode(WIFI_AP)||!WiFi.softAPConfig(IPAddress(192,168,4,1),IPAddress(192,168,4,1),IPAddress(255,255,255,0))||
           !WiFi.softAP("GeekDesk-Recovery",GD_RECOVERY_AP_KEY,1,false,1)||WiFi.getMode()!=WIFI_AP||WiFi.softAPIP()!=IPAddress(192,168,4,1)){WiFi.mode(WIFI_OFF);return false;}
        server_.begin();serving_=true;return true;
    }
    static bool read(WiFiClient& c,uint8_t* buf,size_t n,uint32_t start,uint32_t& last,uint32_t total=kRequestMs,uint32_t idle=kIdleMs){
        size_t pos=0;while(pos<n){uint32_t now=millis();if(expired(now,start,total)||expired(now,last,idle))return false;
            int avail=c.available();if(avail>0){size_t need=n-pos;if(size_t(avail)<need)need=size_t(avail);int got=c.read(buf+pos,need);if(got<=0||size_t(got)>need)return false;pos+=size_t(got);last=millis();}else if(!c.connected())return false;delay(0);}
        return !expired(millis(),start,total);
    }
    static void reply(WiFiClient& c,const char* status,const char* body){
        char h[240];int n=std::snprintf(h,sizeof h,"HTTP/1.1 %s\r\nContent-Type: application/json\r\nContent-Length: %u\r\nCache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\nConnection: close\r\n\r\n",status,unsigned(strlen(body)));
        if(n>0&&size_t(n)<sizeof h){c.write(reinterpret_cast<const uint8_t*>(h),size_t(n));c.write(reinterpret_cast<const uint8_t*>(body),strlen(body));}
    }
    bool request(WiFiClient& c,Credentials& credentials){
        uint32_t start=millis(),last=start;char raw[kHeaderMax];SensitiveBytes wipeHeader(raw,sizeof raw);size_t n=0;
        do{if(n==sizeof raw||!read(c,reinterpret_cast<uint8_t*>(raw+n),1,start,last))return false;++n;}while(n<4||memcmp(raw+n-4,"\r\n\r\n",4));
        const Request req=parse(raw,n,GD_RECOVERY_AUTH_KEY);
        if(req.route==Route::Status){
#if GD_OTA_VERIFY
            constexpr uint32_t floor=ota::kConfiguredFloor;
#else
            constexpr uint32_t floor=0;
#endif
#if defined(GD_OTA_WRITE_ENABLED) && GD_OTA_WRITE_ENABLED == 1
            const char* writer="SIGNED_FIRMWARE_ONLY";const char* stage="8C.5";const char* installation="NOT_APPROVED";
            const char* state=otaStage_.armed()?"ARMED":otaStage_.prepared()?"PREPARED":"IDLE";
            const uint32_t pendingRevision=otaStage_.revision();
#else
            const char* writer="DISABLED";const char* stage="8A.W5.4";const char* installation="BLOCKED";const char* state="IDLE";const uint32_t pendingRevision=0;
#endif
            char body[640];int count=std::snprintf(body,sizeof body,"{\"stage\":\"%s\",\"mode\":\"%s\",\"boot_health\":\"%s\",\"boot_cause\":\"%s\",\"boot_attempts\":%u,\"rtc_ok\":%s,\"trial_allowed\":%s,\"wifi_trial\":\"%s\",\"persistent\":false,\"ota_revision_floor\":%u,\"installation\":\"%s\",\"flash_write_enabled\":false,\"ota_writer\":\"%s\",\"ota_state\":\"%s\",\"ota_pending_revision\":%u}",stage,health_.safe()?"SAFE_MODE":kRecoveryMode,health_.confirmed()?"AP_STABLE":"UNCONFIRMED",boot::name(health_.cause()),unsigned(health_.attempts()),health_.rtcOk()?"true":"false",health_.trialAllowed()?"true":"false",resultName(result_),unsigned(floor),installation,writer,state,unsigned(pendingRevision));if(count>0&&size_t(count)<sizeof body)reply(c,"200 OK",body);return false;}
        if(req.route==Route::OtaVerify){
#if GD_OTA_VERIFY
            if(!health_.trialAllowed()){reply(c,"403 Forbidden","{\"status\":\"BOOT_HEALTH_BLOCKED\"}");return false;}
            ota::Crypto crypto;
            auto reader=[&](uint8_t* p,size_t len){return read(c,p,len,start,last,ota::kTotalMs,ota::kIdleMs);};
            const auto verdict=ota::verify(req.length,ota::kConfiguredFloor,reader,crypto,kImageRole);
            if(verdict==ota::Result::Verified&&!expired(millis(),start,ota::kTotalMs)&&c.available()==0)reply(c,"200 OK","{\"status\":\"SIGNATURE_AND_HASH_MATCH_ONLY\",\"installation\":\"BLOCKED\"}");
            else reply(c,"400 Bad Request","{\"status\":\"REJECTED\"}");
#else
            reply(c,"403 Forbidden","{\"status\":\"OTA_VERIFY_DISABLED\"}");
#endif
            return false;
        }
        if(req.route==Route::OtaStage||req.route==Route::OtaActivate||req.route==Route::OtaAbort){
#if defined(GD_OTA_WRITE_ENABLED) && GD_OTA_WRITE_ENABLED == 1
            // Stable private AP plus valid RTC permits signed recovery even in Safe Mode.
            // Ordinary Wi-Fi trial remains blocked in Safe Mode.
            if(!health_.confirmed()||!health_.rtcOk()||otaStage_.armed()){
                reply(c,"403 Forbidden","{\"status\":\"BOOT_OR_ACTIVATION_BLOCKED\"}");return false;
            }
            if(req.route==Route::OtaStage){
                ota::Crypto crypto;
                auto reader=[&](uint8_t* p,size_t len){return read(c,p,len,start,last,ota::kTotalMs,ota::kIdleMs);};
                if(otaStage_.receive(req.length,ota::kConfiguredFloor,reader,crypto)&&!expired(millis(),start,ota::kTotalMs)&&c.available()==0)
                    reply(c,"200 OK","{\"status\":\"OTA_PREPARED_NOT_ACTIVATED\"}");
                else {otaStage_.abort();reply(c,"400 Bad Request","{\"status\":\"OTA_REJECTED\"}");}
                return false;
            }
            uint8_t command=0;
            if(!read(c,&command,1,start,last)||command!=1||c.available()!=0){reply(c,"400 Bad Request","{\"status\":\"REJECTED\"}");return false;}
            if(req.route==Route::OtaAbort){otaStage_.abort();reply(c,"200 OK","{\"status\":\"OTA_ABORTED\"}");return false;}
            if(!otaStage_.activate()){reply(c,"409 Conflict","{\"status\":\"OTA_ACTIVATION_REJECTED\"}");return false;}
            reply(c,"200 OK","{\"status\":\"OTA_ACTIVATION_ARMED\"}");c.stop();ESP.restart();return false;
#else
            reply(c,"403 Forbidden","{\"status\":\"OTA_WRITE_DISABLED\"}");return false;
#endif
        }
#if defined(GD_OTA_WRITE_ENABLED) && GD_OTA_WRITE_ENABLED == 1
        if(req.route==Route::Trial&&(otaStage_.prepared()||otaStage_.armed())){reply(c,"409 Conflict","{\"status\":\"OTA_SESSION_PENDING\"}");return false;}
#endif
        if(req.route==Route::Trial&&!health_.trialAllowed()){reply(c,"403 Forbidden","{\"status\":\"BOOT_HEALTH_BLOCKED\"}");return false;}
        uint8_t bytes[kBodyMax];SensitiveBytes wipeBody(bytes,sizeof bytes);
        if(req.route!=Route::Trial||!read(c,bytes,req.length,start,last)||!decode(bytes,req.length,credentials)){reply(c,"400 Bad Request","{\"status\":\"REJECTED\"}");return false;}
        reply(c,"202 Accepted","{\"status\":\"TRIAL_ACCEPTED\",\"reconnect_to_recovery_ap\":true}");return true;
    }
    void trial(const Credentials& credentials){
        // Stop serving and disable AP before entering the user's network.
        server_.stop();serving_=false;WiFi.softAPdisconnect(true);WiFi.mode(WIFI_OFF);
        if(!WiFi.mode(WIFI_STA)||WiFi.getMode()!=WIFI_STA){result_=TrialResult::RadioError;accessPoint();return;}
        WiFi.setAutoReconnect(false);started_=millis();result_=TrialResult::Pending;trying_=true;
        WiFi.begin(credentials.ssid,credentials.password);
    }
public:
    bool beginHealth(bool cold){
        if(bootStarted_||!validKey(GD_RECOVERY_AP_KEY)||!validKey(GD_RECOVERY_AUTH_KEY)||sameKey(GD_RECOVERY_AP_KEY,GD_RECOVERY_AUTH_KEY))return false;
        health_.begin(rtc_,cold);bootStarted_=true;return true;
    }
    bool safe()const{return !bootStarted_||health_.safe();}
    void observeNormal(bool healthy){if(bootStarted_)health_.observe(rtc_,healthy,millis());}
    bool activate(){if(!bootStarted_||serving_||trying_)return false;lastRetry_=millis();accessPoint();return true;}
    bool begin(bool cold){return beginHealth(cold)&&activate();}
private:
    void service(){
        if(trying_){result_=observe(WiFi.status()==WL_CONNECTED,WiFi.localIP()!=IPAddress(0,0,0,0),millis(),started_);if(result_!=TrialResult::Pending){trying_=false;lastRetry_=millis();accessPoint();}return;}
        if(!serving_){if(expired(millis(),lastRetry_,2000)){lastRetry_=millis();accessPoint();}return;}
        if(WiFi.getMode()!=WIFI_AP||WiFi.softAPIP()!=IPAddress(192,168,4,1)){server_.stop();serving_=false;WiFi.mode(WIFI_OFF);lastRetry_=millis();return;}
        WiFiClient c=server_.accept();if(c){Credentials credentials{};SensitiveBytes wipeCredentials(&credentials,sizeof credentials);bool accepted=request(c,credentials);c.stop();if(accepted)trial(credentials);}
    }
public:
    void handle(){service();health_.observe(rtc_,serving_&&!trying_&&WiFi.getMode()==WIFI_AP&&!(WiFi.softAPIP()!=IPAddress(192,168,4,1)),millis());}
};
}}
#endif
