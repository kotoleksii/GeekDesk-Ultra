#include <RecoveryCore.h>
#include <cassert>
#include <cstdio>
using namespace geekdesk::recovery;
static unsigned checks=0;
#define CHECK(expr) do{assert(expr);++checks;}while(0)
static std::shared_ptr<FakeConnection> req(std::string path,std::string headers="",std::string body="",std::string key=GD_RECOVERY_AUTH_KEY){
    pending=std::make_shared<FakeConnection>();pending->in=path+" HTTP/1.1\r\nHost: 192.168.4.1\r\nX-GeekDesk-Recovery: "+key+"\r\n"+headers+"\r\n"+body;return pending;
}
int main(){Core core;WiFi.failAp=true;CHECK(core.begin(true));CHECK(!WiFi.serving);CHECK(WiFi.current==WIFI_OFF);fakeMillis+=2000;WiFi.failAp=false;core.handle();CHECK(WiFi.serving&&WiFi.current==WIFI_AP&&!WiFi.persistentValue);
    auto bad=req("POST /wifi-trial","Content-Type: application/octet-stream\r\nContent-Length: 11\r\n",std::string("\1\10A12345678",11),"bad");core.handle();CHECK(bad->closed);CHECK(bad->out.find("REJECTED")!=std::string::npos);CHECK(WiFi.starts==0&&WiFi.serving);
    auto state=req("GET /status");core.handle();CHECK(state->out.find("NOT_RUN")!=std::string::npos);
    auto premature=req("POST /wifi-trial","Content-Type: application/octet-stream\r\nContent-Length: 11\r\n",std::string("\1\10A12345678",11));core.handle();CHECK(premature->out.find("BOOT_HEALTH_BLOCKED")!=std::string::npos&&WiFi.starts==0);
    for(unsigned i=0;i<30;++i){fakeMillis+=1000;core.handle();}
    state=req("GET /status");core.handle();CHECK(state->out.find("AP_STABLE")!=std::string::npos);CHECK(state->out.find("\"trial_allowed\":true")!=std::string::npos);
    auto trial=req("POST /wifi-trial","Content-Type: application/octet-stream\r\nContent-Length: 11\r\n",std::string("\1\10A12345678",11));core.handle();CHECK(trial->closed);CHECK(trial->out.find("TRIAL_ACCEPTED")!=std::string::npos);CHECK(WiFi.starts==1&&WiFi.current==WIFI_STA&&!WiFi.serving);
    WiFi.connected=true;WiFi.ip=false;core.handle();CHECK(!WiFi.serving);WiFi.ip=true;core.handle();CHECK(WiFi.serving&&WiFi.current==WIFI_AP&&!WiFi.connected);state=req("GET /status");core.handle();CHECK(state->out.find("CONNECTED")!=std::string::npos);
    trial=req("POST /wifi-trial","Content-Type: application/octet-stream\r\nContent-Length: 11\r\n",std::string("\1\10A12345678",11));core.handle();CHECK(WiFi.starts==2&&!WiFi.serving);fakeMillis+=kTrialMs;core.handle();CHECK(WiFi.serving&&WiFi.current==WIFI_AP);state=req("GET /status");core.handle();CHECK(state->out.find("TIMED_OUT")!=std::string::npos);
    // Three consecutive unconfirmed boots without a cold reset latch safe mode.
    Core first;CHECK(first.begin(true));Core second;CHECK(second.begin(false));Core third;CHECK(third.begin(false));
    state=req("GET /status");third.handle();CHECK(state->out.find("SAFE_MODE")!=std::string::npos);CHECK(state->out.find("REPEATED_UNCONFIRMED")!=std::string::npos);CHECK(state->out.find("\"boot_attempts\":3")!=std::string::npos);
    for(unsigned i=0;i<30;++i){fakeMillis+=1000;third.handle();}
    state=req("GET /status");third.handle();CHECK(state->out.find("AP_STABLE")!=std::string::npos);CHECK(state->out.find("\"trial_allowed\":false")!=std::string::npos);
    auto forbidden=req("POST /wifi-trial","Content-Type: application/octet-stream\r\nContent-Length: 11\r\n",std::string("\1\10A12345678",11));third.handle();CHECK(forbidden->out.find("BOOT_HEALTH_BLOCKED")!=std::string::npos&&WiFi.starts==2);
    Core latched;CHECK(latched.begin(false));state=req("GET /status");latched.handle();CHECK(state->out.find("SAFE_LATCHED")!=std::string::npos);
    ESP.failWrite=true;Core io;CHECK(io.begin(true));state=req("GET /status");io.handle();CHECK(state->out.find("RTC_IO_ERROR")!=std::string::npos);CHECK(state->out.find("SAFE_MODE")!=std::string::npos);ESP.failWrite=false;
    Core cold;CHECK(cold.begin(true));state=req("GET /status");cold.handle();CHECK(state->out.find("COLD_START")!=std::string::npos);CHECK(state->out.find("RECOVERY_ONLY")!=std::string::npos);
    WiFi.failApIp=true;cold.handle();CHECK(!WiFi.serving);WiFi.failApIp=false;fakeMillis+=2000;cold.handle();CHECK(WiFi.serving);
    // One RTC boot record is shared by normal startup and fallback.
    Core shared;CHECK(!shared.activate());CHECK(shared.beginHealth(true));CHECK(!shared.beginHealth(false));
    const auto bootWrites=ESP.writes;CHECK(shared.activate());CHECK(ESP.writes==bootWrites);CHECK(!shared.activate());
    state=req("GET /status");shared.handle();CHECK(state->out.find("\"boot_attempts\":1")!=std::string::npos);
    for(unsigned i=0;i<31;++i){fakeMillis+=1000;shared.handle();}
    CHECK(ESP.writes==bootWrites+1);
    Core normal;CHECK(normal.beginHealth(true));for(unsigned i=0;i<31;++i){fakeMillis+=1000;normal.observeNormal(true);}
    Core warm;CHECK(warm.beginHealth(false));CHECK(!warm.safe());CHECK(warm.activate());state=req("GET /status");warm.handle();CHECK(state->out.find("PREVIOUS_HEALTHY")!=std::string::npos);
    std::printf("Recovery fake radio adapter: %u/%u PASS\n",checks,checks);
}
