#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecureBearSSL.h>
#include <CertStoreBearSSL.h>
#include <LittleFS.h>
#include <coredecls.h>
#include <user_interface.h>
#include <time.h>
#include <geekdesk/Runtime.h>
#include <geekdesk/Motion.h>
#include <geekdesk/LittleFsStateStore.h>
#include <geekdesk/LocalAdmin.h>
#include <geekdesk/Diagnostics.h>
#include <geekdesk/TftSurface.h>
#include <geekdesk/OpenMeteoArduino.h>
#include <geekdesk/SensitiveBytes.h>
#include <geekdesk/WarningPersistence.h>
#include <geekdesk/RecoveryCore.h>
#include <geekdesk/WifiJournalFs.h>
#include <geekdesk/UnifiedBoot.h>
#include <geekdesk/HttpResponsePolicy.h>

using namespace geekdesk;
namespace {
constexpr char kyivTZ[]="EET-2EEST,M3.5.0/3,M10.5.0/4";
constexpr int backlight=5;
ScreenRenderer* renderer=nullptr;
// Volatile keeps the complete target code linked even in a build-only candidate.
volatile bool hardwareApproved=GD_VERIFIED_HARDWARE!=0;
Runtime runtime;
SettingsController settingsController;
LittleFsStateStore settingsStorage;
WarningPersistence warningPersistence;
bool warningWriteFailed=false;
WifiDiagnostics wifiDiagnostics;
RuntimeDiagnostics diagnostics;
bool serviceAdminForeground();
LocalAdmin localAdmin(runtime,settingsController,settingsStorage,wifiDiagnostics,diagnostics,serviceAdminForeground);
BearSSL::CertStore certs;
BearSSL::Session alertTlsSession,weatherTlsSession;
uint32_t alertSessionSavedAt=0,weatherSessionSavedAt=0;
bool alertSessionValid=false,weatherSessionValid=false;
char body[4097];
char token[257];
bool ready=false,certReady=false,adminStartAttempted=false;
#if GD_RECOVERY_PRIVATE
recovery::Core recoveryCore;
bool recoveryActive=false;
#if defined(GD_RECOVERY_UNIFIED) && GD_RECOVERY_UNIFIED
bool normalPending=false;
uint32_t normalStarted=0;
#endif
#endif
volatile bool timeEvent=false;
uint8_t lastBrightness=255;
Screen lastScreen=Screen::Clock;uint32_t screenChangedAt=0;uint8_t lastPwm=255;
uint32_t lastDraw=0,lastDiagnostic=0;
uint32_t maxDrawGap=0,maxAlertMs=0,maxWeatherMs=0,maxAdminMs=0;
void tick(){
    const bool online=WiFi.status()==WL_CONNECTED;
    runtime.tick(millis(),online);
    wifiDiagnostics.observe(online,runtime.monotonicNow());
}
void onTime(){timeEvent=true;}
void logBoot(const __FlashStringHelper* message){Serial.print(F("GEEKDESK: "));Serial.println(message);}
void logLocalAdminFailure(){Serial.printf_P(PSTR("LocalAdmin: startup_failed reason=%u\n"),unsigned(localAdmin.startError()));}
bool calendar(uint64_t utc,DisplayData& d){
    const time_t t=static_cast<time_t>(utc);if(uint64_t(t)!=utc)return false;
    tm local{};if(!localtime_r(&t,&local))return false;
    d.hour=local.tm_hour;d.minute=local.tm_min;d.weekday=(local.tm_wday+6)%7;d.day=local.tm_mday;d.month=local.tm_mon+1;return true;
}
bool forecastHour(uint64_t utc,int32_t utcOffset,uint8_t& hour){
    return localWeatherHour(utc,utcOffset,hour);
}
void persistWarning(){
    const auto result=warningPersistence.sync(runtime.settings().territory,runtime.alertView(),runtime.monotonicNow(),settingsStorage);
    if(result==WarningPersistence::Result::Failed&&!warningWriteFailed){
        warningWriteFailed=true;logBoot(F("Не вдалося зберегти стан тривоги; повтор заплановано"));
    }else if(!warningPersistence.pending()&&warningWriteFailed){
        warningWriteFailed=false;logBoot(F("Чергу збереження стану тривоги закрито"));
    }
}
void draw(){
    auto f=runtime.frame(calendar);
    const bool motionOn=!runtime.settings().reduceMotion;
    const uint32_t now=millis();
    // A screen change restarts the backlight ramp; alerts always appear at once.
    if(f.policy.screen!=lastScreen){lastScreen=f.policy.screen;screenChangedAt=now;}
    const bool ramp=motionOn&&f.policy.screen!=Screen::Warning&&!f.display.alert.warning;
    const uint8_t level=motion::fadeInBrightness(now-screenChangedAt,f.policy.brightness,ramp);
    if(level!=lastBrightness){analogWrite(backlight,100-level);lastBrightness=level;}
    renderer->render(f.display,f.weather,runtime.settings().city,f.policy.screen,f.policy.nightTint,forecastHour,
                     f.policy.allowAlertOverride,f.bootLevel);
    renderer->motion(f.display,f.policy.screen,f.policy.nightTint,now,motionOn);
}
// Foreground checkpoints only: never render or re-enter HTTP from a TLS callback.
void serviceForeground(bool forceDraw=false){
    tick();
    if(timeEvent){timeEvent=false;time_t utc=time(nullptr);if(utc>0)runtime.synchronize(uint64_t(utc));}
    const uint32_t now=millis(),gap=now-lastDraw;
    if(forceDraw||gap>=100){
        if(gap>maxDrawGap)maxDrawGap=gap;
        diagnostics.maxDrawGapMs=maxDrawGap;
        lastDraw=now;draw();tick();
    }
}
// Called only between completed TLS operations. Never starts network work.
bool serviceAdminForeground(){
    serviceForeground();
    const bool alertReady=certReady&&token[0]&&runtime.hasAlertRegion()&&runtime.time().valid&&WiFi.status()==WL_CONNECTED;
    return !alertReady||runtime.alertDueIn()>0;
}
void recordDuration(uint32_t started,uint32_t& maximum,uint32_t& diagnosticMaximum){
    const uint32_t elapsed=millis()-started;
    if(elapsed>maximum)maximum=elapsed;
    if(elapsed>diagnosticMaximum)diagnosticMaximum=elapsed;
}
bool readField(JsonVariantConst v,char* out,size_t cap,bool optional=false){
    if(v.isNull()&&optional){out[0]=0;return true;}
    const char* value=v.as<const char*>();if(!value)return false;
    size_t n=strlen(value);if(n>=cap||(!n&&!optional))return false;
    for(size_t i=0;i<n;++i)if(uint8_t(value[i])<32||uint8_t(value[i])==127)return false;
    memcpy(out,value,n+1);return true;
}
// Runs in its own frame: building the certificate index needs over 1.4 KB of loop stack.
__attribute__((noinline)) bool openStorage(){
    // No auto-format, no default credentials, no public setup endpoint.
    // BearSSL may rebuild its certificate index on the approved filesystem.
    LittleFSConfig fsConfig;fsConfig.setAutoFormat(false);LittleFS.setConfig(fsConfig);
    if(!LittleFS.begin()){logBoot(F("Не вдалося змонтувати LittleFS; конфігурацію не завантажено"));return false;}
    if(!settingsStorage.begin()){logBoot(F("Обидва записи налаштувань непридатні; конфігурацію заблоковано, файли збережено"));return false;}
    if(settingsStorage.recovered())logBoot(F("Сховище пошкоджене; використано останній валідний запис"));
    const PersistentState& state=settingsStorage.state();
    if(!settingsController.restore(state.settings,state.revision)||!runtime.configure(settingsController.current())){
        logBoot(F("Збережені налаштування не пройшли перевірку"));return false;
    }
    certReady=certs.initCertStore(LittleFS,"/certs.idx","/certs.ar")>0;
    if(!certReady)logBoot(F("CertStore відсутній; перевірка зовнішнього TLS недоступна"));
    return true;
}
bool provision(){
    if(!openStorage())return false;
    const PersistentState& stored=settingsStorage.state();
    // No request runs during provisioning, so the response buffer can hold the configuration.
    static_assert(sizeof(body)>=1025,"configuration buffer is too small");
    char* const configBytes=body;
    SensitiveBytes wipeConfig(configBytes,1025);
    File file=LittleFS.open("/local.json","r");
    if(!file||file.size()>1024){if(file)file.close();logBoot(F("/local.json відсутній або завеликий; Wi-Fi не запускається"));return false;}
    const size_t configSize=file.size();
    const size_t bytesRead=file.read(reinterpret_cast<uint8_t*>(configBytes),configSize);
    file.close();
    if(bytesRead!=configSize){logBoot(F("Не вдалося повністю прочитати /local.json; Wi-Fi не запускається"));return false;}
    configBytes[configSize]=0;
    DynamicJsonDocument doc(1536);
    // Mutable input enables zero-copy parsing; the source buffer is wiped on every exit path.
    if(deserializeJson(doc,configBytes)){logBoot(F("Помилка JSON у /local.json; Wi-Fi не запускається"));return false;}
    char ssid[33]={},password[65]={};
    SensitiveBytes wipeSsid(ssid,sizeof(ssid)),wipePassword(password,sizeof(password));
    Settings s=settingsController.current();
    auto clearCredentials=[&](){
        SensitiveBytes wipeSsidNow(ssid,sizeof(ssid));
        SensitiveBytes wipePasswordNow(password,sizeof(password));
        SensitiveBytes wipeTokenNow(token,sizeof(token));
    };
    // The journal is authoritative if present; legacy JSON is used only for an empty journal.
    provisioning::WifiJournalFs wifiBackend;provisioning::Journal wifiJournal;
    const auto wifiState=wifiJournal.load(wifiBackend);
    recovery::Credentials journalCredentials{};SensitiveBytes wipeJournal(&journalCredentials,sizeof journalCredentials);
    bool wifiOk=false;
    if(wifiState==provisioning::Status::Empty){
        wifiOk=readField(doc["ssid"],ssid,sizeof(ssid))&&readField(doc["password"],password,sizeof(password),true);
    }else if(wifiJournal.credentials(journalCredentials)){
        memcpy(ssid,journalCredentials.ssid,sizeof(ssid));memcpy(password,journalCredentials.password,sizeof(journalCredentials.password));wifiOk=true;
    }
    const char* alertTokenField=doc["alertsInUaToken"].isNull()?"ukraineAlarmToken":"alertsInUaToken";
    bool invalidAlertToken=!readField(doc[alertTokenField],token,sizeof(token),true)||!validOptionalAlertsInUaToken(token);
    if(invalidAlertToken)std::memset(token,0,sizeof(token));
    if(!wifiOk){
        clearCredentials();logBoot(F("Некоректні Wi-Fi поля /local.json; секрети не виводяться у журнал"));return false;
    }
    if(!stored.sequence&&!doc["territory"].isNull()){
        if(!doc["territory"].is<unsigned>()||doc["territory"].as<unsigned>()!=12){clearCredentials();logBoot(F("Непідтверджена територія у /local.json"));return false;}s.territory=12;
    }
    if(!sameSettings(s,settingsController.current())){
        ChangeSet changes;
        if(settingsController.save(s,settingsController.revision(),settingsStorage,changes)!=SaveResult::Saved){clearCredentials();logBoot(F("Не вдалося зберегти початкові налаштування"));return false;}
    }
    if(!runtime.configure(settingsController.current())){clearCredentials();logBoot(F("Початкова конфігурація Runtime відхилена"));return false;}
    if(stored.warning&&stored.warningUid==runtime.settings().territory)runtime.restoreWarning(stored.warningUid);
    if(invalidAlertToken)logBoot(F("Alerts.in.ua token некоректний; моніторинг вимкнено, стан Unknown"));
    else if(!token[0])logBoot(F("Alerts.in.ua token не задано; моніторинг вимкнено, стан Unknown"));
    if(!runtime.hasAlertRegion())logBoot(F("Територію для Alerts.in.ua не обрано; моніторинг вимкнено"));
    WiFi.persistent(false);WiFi.mode(WIFI_STA);WiFi.setAutoReconnect(true);WiFi.begin(ssid,password);
    { SensitiveBytes wipePasswordNow(password,sizeof(password)); }
    logBoot(F("Конфігурацію завантажено; підключення Wi-Fi запущено"));return true;
}
struct Response { AlertHttpResult meta{false,false,false,0,false,0};size_t size=0; };
class BoundedBodyStream final:public Stream {
public:
    BoundedBodyStream(char* destination,size_t capacity):destination_(destination),capacity_(capacity){}
    int available()override{return 0;}
    int read()override{return -1;}
    int peek()override{return -1;}
    void flush()override{}
    int availableForWrite()override{return capacity_>size_?int(capacity_-size_):0;}
    bool outputCanTimeout()override{return false;}
    size_t write(uint8_t value)override{
        if(size_>=capacity_)return 0;
        destination_[size_++]=char(value);return 1;
    }
    size_t size()const{return size_;}
private:
    char* destination_;size_t capacity_,size_=0;
};
// The token must not stay on the stack while TLS runs: a crash dump could expose it.
__attribute__((noinline)) void addAuthorization(HTTPClient& http){
    String value;value.reserve(sizeof("Bearer ")+strlen(token));
    value+=F("Bearer ");value+=token;
    http.addHeader(F("Authorization"),value);
    SensitiveBytes wipeValue(value.begin(),value.length()+1);
}
Response fetch(const Request& job,const char* url,bool auth){
    Response r;
    const uint32_t transactionStarted=millis();
    tick();
    const uint32_t freeHeap=ESP.getFreeHeap();
    const uint32_t maxBlock=ESP.getMaxFreeBlockSize();
    // TLS record buffers live in the Core patch's static 9120-byte arena, so the former 24000-byte heap
    // floor drops by that amount. The largest remaining allocation is the 3720-byte BearSSL context.
    constexpr uint32_t minimumHeap=14880UL,minimumBlock=6000UL;
    const bool preflightOk=!runtime.cancelled()&&certReady&&runtime.time().valid&&freeHeap>=minimumHeap&&maxBlock>=minimumBlock;
    if(!preflightOk){
        if(auth)Serial.printf_P(PSTR("Alerts.in.ua preflight denied: heap=%u maxBlock=%u minHeap=%u minBlock=%u cert=%u time=%u cancelled=%u\n"),unsigned(freeHeap),unsigned(maxBlock),unsigned(minimumHeap),unsigned(minimumBlock),unsigned(certReady),unsigned(runtime.time().valid),unsigned(runtime.cancelled()));
        if(!auth)Serial.printf_P(PSTR("weather preflight denied: heap=%u maxBlock=%u cert=%u time=%u cancelled=%u\n"),unsigned(freeHeap),unsigned(maxBlock),unsigned(certReady),unsigned(runtime.time().valid),unsigned(runtime.cancelled()));
        return r;
    }
    // Share the scheduler's total request budget across DNS, TCP, TLS and HTTP I/O.
    // This remains synchronous; target latency and watchdog behavior need measurement.
    BearSSL::Session& session=auth?alertTlsSession:weatherTlsSession;
    uint32_t& sessionSavedAt=auth?alertSessionSavedAt:weatherSessionSavedAt;
    bool& sessionValid=auth?alertSessionValid:weatherSessionValid;
    // Keep volatile, peer-specific resumption data for a fixed maximum of ten minutes.
    if(sessionValid&&uint32_t(millis()-sessionSavedAt)>=600000UL){session=BearSSL::Session();sessionValid=false;}
    BearSSL::WiFiClientSecure client;client.setCertStore(&certs);client.setSession(&session);client.setSecureTimeout(auth?6000:4000);client.setTimeout(1000);
    const bool useMfln=!auth;
    // Weather requires 4096-byte MFLN; Alerts uses an 8192-byte TLS input buffer.
    if(!client.setSSLVersion(BR_TLS12,BR_TLS12)){
        if(auth)logBoot(F("Alerts.in.ua TLS 1.2 недоступний"));
        return r;
    }
    client.setBufferSizes(useMfln?4096:8192,512);
    // Alerts.in.ua offers equally trusted ECDSA P-384 and RSA chains and prefers ECDSA. P-384 verification
    // is slow enough here to miss the handshake deadline, so offer only forward-secret RSA suites.
    static const uint16_t alertCiphers[] PROGMEM={BR_TLS_ECDHE_RSA_WITH_CHACHA20_POLY1305_SHA256,
        BR_TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256,BR_TLS_ECDHE_RSA_WITH_AES_256_GCM_SHA384};
    if(auth&&!client.setCiphers(alertCiphers,sizeof(alertCiphers)/sizeof(alertCiphers[0]))){
        logBoot(F("Alerts.in.ua: не вдалося задати набір шифрів"));
        return r;
    }
    const uint64_t monoNow=runtime.monotonicNow();
    client.setRequestTimeout(job.deadline>monoNow?uint32_t(job.deadline-monoNow):0);
    HTTPClient http;http.useHTTP10(auth);http.setTimeout(auth?2000:1000);http.setReuse(!auth);http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
    const char* keys[]={"Age","Content-Encoding","Transfer-Encoding","Content-Length"};http.collectHeaders(keys,4);
    if(!http.begin(client,url)){
        if(auth)logBoot(F("Alerts.in.ua HTTPS connection не створено"));
        return r;
    }
    http.addHeader("Accept-Encoding","identity");http.addHeader("Cache-Control","no-cache");
    if(auth)addAuthorization(http);
    const uint32_t requestStarted=millis();
    // Core yield calls service the SDK, not loop(); drawing resumes after this call returns.
    const int code=http.GET();
    const uint32_t getMs=millis()-requestStarted;
    const int sslError=client.getLastSSLError();
    const BearSSL::HandshakeStats handshake=client.handshakeStats();
    const uint32_t openHeap=ESP.getFreeHeap(),openBlock=ESP.getMaxFreeBlockSize();
    const bool connectionAlive=useMfln&&client.connected();
    const bool mflnNegotiated=useMfln&&client.getMFLNStatus()!=0;
    const bool mflnOk=!useMfln||(connectionAlive&&mflnNegotiated);
    serviceForeground();
    const uint32_t bodyStarted=millis();
    r.meta.status=code>0?uint16_t(code):0;r.meta.verifiedTls=code>0&&mflnOk;r.meta.exactEndpoint=code>0;
    if(useMfln&&code>0&&!mflnOk){
        if(auth)logBoot(F("Alerts.in.ua: TLS MFLN 4096 не узгоджено; відповідь відхилено"));
        else logBoot(F("Open-Meteo: TLS MFLN 4096 не узгоджено; відповідь відхилено"));
    }
    if(useMfln)Serial.printf_P(PSTR("weather HTTPS: status=%d connected=%u mfln4096=%u heap=%u maxBlock=%u\n"),code,unsigned(connectionAlive),unsigned(mflnOk),unsigned(ESP.getFreeHeap()),unsigned(ESP.getMaxFreeBlockSize()));
    const auto age=http.header("Age");
    const int length=http.getSize();const auto encoding=http.header("Content-Encoding");const auto transfer=http.header("Transfer-Encoding");
    const bool hasContentLength=http.hasHeader("Content-Length");
    const auto contentLength=http.header("Content-Length");
    const bool hasTransferEncoding=http.hasHeader("Transfer-Encoding");
    const HttpResponsePolicy response=classifyHttpResponse(code,hasContentLength,contentLength.c_str(),length,
        hasTransferEncoding,transfer.c_str(),encoding.c_str(),!auth,auth,AlertsInUaDecoder::maxBody,
        age.length()!=0,age.c_str());
    r.meta.cacheAgeKnown=response.cacheAgeKnown;r.meta.cacheAgeSeconds=response.cacheAgeSeconds;
    const auto framing=response.framing;
    const bool fixedLength=framing==HttpBodyFraming::ContentLength;
    const bool closeDelimited=framing==HttpBodyFraming::CloseDelimited;
    const bool chunkedWeather=!auth&&framing==HttpBodyFraming::Chunked;
    const bool identityEncoding=response.identityEncoding;
    if(useMfln)Serial.printf_P(PSTR("Open-Meteo framing: code=%d parsedLength=%d hasLength=%u headerLength=%u hasTransfer=%u chunked=%u encodingIdentity=%u agePresent=%u framing=%u mfln=%u alive=%u\n"),code,length,unsigned(hasContentLength),unsigned(contentLength.length()!=0),unsigned(hasTransferEncoding),unsigned(chunkedWeather),unsigned(identityEncoding),unsigned(r.meta.cacheAgeKnown),unsigned(framing),unsigned(mflnOk),unsigned(connectionAlive));
    // Alerts.in.ua uses HTTP/1.0 and may delimit an identity body by connection close.
    // Weather accepts exact Content-Length or a single bounded chunked identity body.
    if(mflnOk&&response.bodyAccepted()&&(fixedLength||closeDelimited)){
        auto* stream=http.getStreamPtr();
        if(fixedLength){
            while(stream&&r.size<size_t(length)&&!runtime.cancelled()){
                int available=stream->available();if(available>0){int remaining=length-int(r.size);if(available>remaining)available=remaining;int n=stream->read(reinterpret_cast<uint8_t*>(body+r.size),available);if(n>0)r.size+=size_t(n);else break;}
                else if(!http.connected())break;
                delay(1);serviceForeground();
            }
            r.meta.completeBody=r.size==size_t(length)&&!runtime.cancelled();
        }else{
            bool peerClosed=false,overflow=false;
            while(stream&&!runtime.cancelled()){
                const int available=stream->available();
                if(available>0){
                    const size_t room=AlertsInUaDecoder::maxBody-r.size;
                    if(!room){overflow=true;break;}
                    const size_t take=size_t(available)<room?size_t(available):room;
                    const int n=stream->read(reinterpret_cast<uint8_t*>(body+r.size),take);
                    if(n>0)r.size+=size_t(n);else break;
                }else if(!http.connected()){
                    peerClosed=true;break;
                }
                delay(1);serviceForeground();
            }
            r.meta.completeBody=peerClosed&&!overflow&&r.size>0&&!runtime.cancelled();
        }
        body[r.size]=0;
    }else if(mflnOk&&response.bodyAccepted()&&chunkedWeather){
        BoundedBodyStream sink(body,sizeof(body)-1);
        const int written=http.writeToStream(&sink);
        r.size=sink.size();
        r.meta.completeBody=written>0&&size_t(written)==r.size&&r.size>0&&!runtime.cancelled();
        body[r.size]=0;
    }
    const uint32_t bodyMs=millis()-bodyStarted;
    const uint32_t closeStarted=millis();
    http.end();client.stop();client.clearRequestTimeout();serviceForeground();
    const uint32_t closeMs=millis()-closeStarted;
    const uint32_t totalMs=millis()-transactionStarted;
    RequestTimingSnapshot& timing=auth?diagnostics.alerts:diagnostics.weather;
    timing.getMs=getMs;timing.bodyMs=bodyMs;timing.closeMs=closeMs;timing.totalMs=totalMs;
    timing.sampledAtMs=millis();timing.valid=true;
    if(r.meta.verifiedTls&&!sessionValid){sessionSavedAt=millis();sessionValid=true;}
    if(runtime.cancelled()||job.job==Job::None)r.meta.completeBody=false;
    if(auth)Serial.printf_P(PSTR("Alerts.in.ua HTTPS: httpCode=%d sslError=%d status=%u tls=%u mfln4096=%u complete=%u bytes=%u heap=%u maxBlock=%u\n"),code,sslError,unsigned(r.meta.status),unsigned(r.meta.verifiedTls),unsigned(mflnNegotiated),unsigned(r.meta.completeBody),unsigned(r.size),unsigned(ESP.getFreeHeap()),unsigned(ESP.getMaxFreeBlockSize()));
    Serial.printf_P(PSTR("%s timing: GET=%lu ms body=%lu ms close=%lu ms total=%lu ms\n"),auth?"Alerts.in.ua":"Open-Meteo",static_cast<unsigned long>(getMs),static_cast<unsigned long>(bodyMs),static_cast<unsigned long>(closeMs),static_cast<unsigned long>(totalMs));
    // Before = preflight, open = after GET with TLS buffers held, after = transport closed.
    Serial.printf_P(PSTR("%s connect: dns=%lu ms tcp=%lu ms tls=%lu ms maxStep=%lu ms resumed=%u cpu=%u MHz\n"),auth?"Alerts.in.ua":"Open-Meteo",static_cast<unsigned long>(handshake.dnsMs),static_cast<unsigned long>(handshake.tcpMs),static_cast<unsigned long>(handshake.tlsMs),static_cast<unsigned long>(handshake.maxStepMs),unsigned(handshake.resumed),unsigned(ESP.getCpuFreqMHz()));
    Serial.printf_P(PSTR("%s memory: before=%u/%u open=%u/%u after=%u/%u\n"),auth?"Alerts.in.ua":"Open-Meteo",unsigned(freeHeap),unsigned(maxBlock),unsigned(openHeap),unsigned(openBlock),unsigned(ESP.getFreeHeap()),unsigned(ESP.getMaxFreeBlockSize()));
    return r;
}
// Separate frames: fetch() redraws the screen, so its callers must leave room on the 4096-byte loop stack.
__attribute__((noinline)) void alertRequest(const Request& job){
    const auto r=fetch(job,alertsInUaMapUrl,true);
    const bool accepted=runtime.completeAlert(job,r.meta,body,r.size);
    const auto view=runtime.alertView();
    Serial.printf_P(PSTR("Alerts.in.ua decision: accepted=%u state=%u current=%u threat=%u\n"),unsigned(accepted),unsigned(view.state),unsigned(view.current),unsigned(view.level));
    serviceForeground(true);persistWarning();
}
__attribute__((noinline)) void completeWeatherRequest(const Request& job,const Response* r){
    WeatherSample sample;bool ok=false;
    if(r){
        const auto t=runtime.time();
        const bool eligible=r->meta.verifiedTls&&r->meta.exactEndpoint&&r->meta.status==200&&r->meta.completeBody&&t.valid;
        ok=eligible&&decodeWeatherBody(body,r->size,t.utcSeconds,sample);
        Serial.printf_P(PSTR("Open-Meteo sample: status=%u tls=%u complete=%u bytes=%u decoded=%u\n"),unsigned(r->meta.status),unsigned(r->meta.verifiedTls),unsigned(r->meta.completeBody),unsigned(r->size),unsigned(ok));
    }
    tick();
    const bool accepted=runtime.completeWeather(job,ok,sample);
    Serial.printf_P(PSTR("Open-Meteo cache: accepted=%u\n"),unsigned(accepted));
}
__attribute__((noinline)) void weatherRequest(const Request& job){
    // HTTPClient copies the URL before fetch() reuses this buffer for the response.
    if(!weatherUrl(body,512,runtime.settings().latitude,runtime.settings().longitude)){completeWeatherRequest(job,nullptr);return;}
    const auto r=fetch(job,body,false);
    completeWeatherRequest(job,&r);
}
void network(){
    const auto job=runtime.start(certReady,token[0]!=0);if(job.job==Job::None)return;
    const uint32_t started=millis();
    if(job.job==Job::Alert)alertRequest(job);else weatherRequest(job);
    if(job.job==Job::Alert)recordDuration(started,maxAlertMs,diagnostics.maxAlertCycleMs);
    else recordDuration(started,maxWeatherMs,diagnostics.maxWeatherCycleMs);
}
}
namespace {
void startNormal(bool preprovisioned){
    pinMode(backlight,OUTPUT);digitalWrite(backlight,HIGH);analogWriteRange(100);analogWriteFreq(1000);
    static TFT_eSPI tft;static TftSurface surface(tft);static ScreenRenderer screen(surface);renderer=&screen;
    tft.init();tft.setRotation(0);tft.fillScreen(TFT_BLACK);
    settimeofday_cb(onTime);configTime(kyivTZ,"pool.ntp.org","time.cloudflare.com");
    if(preprovisioned){
        adminStartAttempted=true;
        if(!localAdmin.begin())logLocalAdminFailure();
    }else provision();
    tick();ready=true;lastDraw=millis();draw();
    Serial.printf_P(PSTR("boot memory: heap=%u maxBlock=%u\n"),unsigned(ESP.getFreeHeap()),unsigned(ESP.getMaxFreeBlockSize()));
}
#if GD_RECOVERY_PRIVATE && defined(GD_RECOVERY_UNIFIED) && GD_RECOVERY_UNIFIED
void enterRecovery(){
    // Called only before normal display/admin/service initialization.
    normalPending=false;ready=false;certReady=false;
    SensitiveBytes wipeTokenNow(token,sizeof(token));
    recoveryActive=recoveryCore.activate();
}
#endif
}
// One line per start: the reason separates a power cycle from a crash or watchdog restart.
static void logResetReason(){
    const auto* info=ESP.getResetInfoPtr();
    Serial.printf_P(PSTR("\nBoot: reset reason=%u (%s)\n"),info?unsigned(info->reason):0u,ESP.getResetReason().c_str());
}
void setup(){
    Serial.begin(115200);
    logResetReason();
#if GD_RECOVERY_PRIVATE && defined(GD_RECOVERY_UNIFIED) && GD_RECOVERY_UNIFIED
    const auto* reset=ESP.getResetInfoPtr();
    const auto real=ESP.getFlashChipRealSize(),configured=ESP.getFlashChipSize();
    if(unified::select(true,true,hardwareApproved,real,configured,false)==unified::Mode::Blocked||
       !recoveryCore.beginHealth(reset&&reset->reason==REASON_DEFAULT_RST)){logBoot(F("Unified-профіль заблоковано"));return;}
    if(unified::select(true,true,hardwareApproved,real,configured,recoveryCore.safe())==unified::Mode::Recovery){enterRecovery();return;}
    if(!provision()){enterRecovery();return;}
    normalStarted=millis();normalPending=true;return;
#elif GD_RECOVERY_PRIVATE
    if(recovery::canStart(true,hardwareApproved,ESP.getFlashChipRealSize(),ESP.getFlashChipSize())){
        // SDK reason 0 is default/power-on reset; a missing record on warm reset fails closed.
        const auto* reset=ESP.getResetInfoPtr();
        recoveryActive=recoveryCore.begin(reset&&reset->reason==REASON_DEFAULT_RST);return;
    }
    logBoot(F("Приватний Recovery-профіль заблоковано"));return;
#else
    // Public unverified builds do not touch GPIO, Wi-Fi or LittleFS.
    if(!hardwareApproved||ESP.getFlashChipRealSize()!=4194304UL){logBoot(F("Апаратний запуск заблоковано"));return;}
    startNormal(false);
#endif
}
void loop(){
#if GD_RECOVERY_PRIVATE
    if(recoveryActive){recoveryCore.handle();delay(1);return;}
#if defined(GD_RECOVERY_UNIFIED) && GD_RECOVERY_UNIFIED
    if(normalPending){
        const auto state=unified::connection(WiFi.status()==WL_CONNECTED,WiFi.localIP()!=IPAddress(0,0,0,0),millis(),normalStarted);
        if(state==unified::Connection::Recovery)enterRecovery();
        else if(state==unified::Connection::Normal){normalPending=false;startNormal(true);}
        delay(1);return;
    }
#endif
#endif
    if(!ready){delay(100);return;}
    static IPAddress lastAdminIp(0,0,0,0);
    const IPAddress adminIp=WiFi.localIP();
    if(!adminStartAttempted&&WiFi.status()==WL_CONNECTED&&adminIp!=IPAddress(0,0,0,0)){
        adminStartAttempted=true;
        if(!localAdmin.begin())logLocalAdminFailure();
        Serial.printf_P(PSTR("LocalAdmin memory: heap=%u maxBlock=%u\n"),unsigned(ESP.getFreeHeap()),unsigned(ESP.getMaxFreeBlockSize()));
    }
    if(localAdmin.active()&&WiFi.status()==WL_CONNECTED&&adminIp!=IPAddress(0,0,0,0)&&adminIp!=lastAdminIp){
        Serial.printf_P(PSTR("LocalAdmin: https://%u.%u.%u.%u/ (без пароля, локальна підмережа)\n"),unsigned(adminIp[0]),unsigned(adminIp[1]),unsigned(adminIp[2]),unsigned(adminIp[3]));
        lastAdminIp=adminIp;
    }
    serviceForeground();
    persistWarning();
    serviceForeground();
    const bool alertTransportReady=certReady&&token[0]&&runtime.hasAlertRegion()&&runtime.time().valid&&WiFi.status()==WL_CONNECTED;
    if(localAdmin.active()&&localAdminWindowSafe(runtime.busy(),alertTransportReady,
                                                 runtime.alertDueIn(),LocalAdmin::maximumTransactionMs)){
        const uint32_t started=millis();localAdmin.handle();recordDuration(started,maxAdminMs,diagnostics.maxAdminCycleMs);serviceForeground();
    }
    network();
    serviceForeground();
    if(uint32_t(millis()-lastDiagnostic)>=60000){lastDiagnostic=millis();Serial.printf_P(PSTR("heap=%u maxBlock=%u drawGapMaxMs=%lu alertMaxMs=%lu weatherMaxMs=%lu adminMaxMs=%lu stackFreeMin=%u\n"),ESP.getFreeHeap(),ESP.getMaxFreeBlockSize(),static_cast<unsigned long>(maxDrawGap),static_cast<unsigned long>(maxAlertMs),static_cast<unsigned long>(maxWeatherMs),static_cast<unsigned long>(maxAdminMs),unsigned(ESP.getFreeContStack()));}
#if GD_RECOVERY_PRIVATE && defined(GD_RECOVERY_UNIFIED) && GD_RECOVERY_UNIFIED
    recoveryCore.observeNormal(ready&&WiFi.status()==WL_CONNECTED&&WiFi.localIP()!=IPAddress(0,0,0,0));
#endif
    delay(1);
}
