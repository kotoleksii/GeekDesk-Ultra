#include <RecoveryCore.h>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace geekdesk;
static unsigned checks=0;
#define CHECK(x) do{assert((x));++checks;}while(0)
static std::string load(const char* p){std::ifstream f(p,std::ios::binary);assert(f);return {std::istreambuf_iterator<char>(f),std::istreambuf_iterator<char>()};}
static std::string call(recovery::Core& c,const char* route,const std::string& data,const char* key=GD_RECOVERY_AUTH_KEY){
    auto req=std::make_shared<FakeConnection>();
    req->in=std::string("POST ")+route+" HTTP/1.1\r\nHost: 192.168.4.1\r\nX-GeekDesk-Recovery: "+key+"\r\nContent-Type: application/octet-stream\r\nContent-Length: "+std::to_string(data.size())+"\r\n\r\n"+data;
    pending=req;c.handle();CHECK(req->closed);return req->out;
}
static bool has(const std::string& s,const char* text){return s.find(text)!=std::string::npos;}
static std::string status(recovery::Core& c){auto req=std::make_shared<FakeConnection>();req->in="GET /status HTTP/1.1\r\nHost: 192.168.4.1\r\nX-GeekDesk-Recovery: "+std::string(GD_RECOVERY_AUTH_KEY)+"\r\n\r\n";pending=req;c.handle();CHECK(req->closed);return req->out;}
static void stable(recovery::Core& c){for(int i=0;i<31;++i){fakeMillis+=1000;c.handle();}}
int main(int argc,char** argv){
    assert(argc==4);const auto good=load(argv[1]),other=load(argv[2]),old=load(argv[3]);
    CHECK(good.size()>ota::kPrefix+ota::kSector*2);
    const uint32_t n=uint32_t(good.size()-ota::kPrefix),start=ota::kStageEnd-ota::sectorRound(n);
    std::memcpy(ESP.flash.data(),good.data()+ota::kPrefix,ota::kSector);
    const auto initial=ESP.flash;
    recovery::Core c;CHECK(c.begin(true));
    CHECK(has(call(c,"/ota-stage",good),"BOOT_OR_ACTIVATION_BLOCKED"));CHECK(ESP.flashWrites==0);
    stable(c);CHECK(has(status(c),"SIGNED_FIRMWARE_ONLY"));
    CHECK(has(call(c,"/ota-stage",good,"bad"),"REJECTED"));CHECK(ESP.flashWrites==0);
    CHECK(has(call(c,"/ota-stage",other),"OTA_REJECTED"));CHECK(ESP.flashWrites==0);
    CHECK(has(call(c,"/ota-stage",old),"OTA_REJECTED"));CHECK(ESP.flashWrites==0);
    ESP.realSize=2097152;CHECK(has(call(c,"/ota-stage",good),"OTA_REJECTED"));ESP.realSize=4194304;CHECK(ESP.flashWrites==0);
    ESP.heap=11999;CHECK(has(call(c,"/ota-stage",good),"OTA_REJECTED"));ESP.heap=24000;CHECK(ESP.flashWrites==0);
    ESP.flash[0]^=1;CHECK(has(call(c,"/ota-stage",good),"OTA_REJECTED"));ESP.flash[0]^=1;CHECK(ESP.flashWrites==0);
    CHECK(has(call(c,"/ota-activate",std::string(1,'\x01')),"OTA_ACTIVATION_REJECTED"));CHECK(!fakeEbootArmed&&ESP.restarts==0);
    auto bad=good;bad.back()^=1;CHECK(has(call(c,"/ota-stage",bad),"OTA_REJECTED"));CHECK(!fakeEbootArmed&&ESP.restarts==0);
    CHECK(std::equal(initial.begin(),initial.begin()+start,ESP.flash.begin()));CHECK(std::equal(initial.begin()+ota::kStageEnd,initial.end(),ESP.flash.begin()+ota::kStageEnd));
    ESP.corruptFlashWrite=true;CHECK(has(call(c,"/ota-stage",good),"OTA_REJECTED"));ESP.corruptFlashWrite=false;
    CHECK(has(call(c,"/ota-stage",good),"OTA_PREPARED_NOT_ACTIVATED"));CHECK(!fakeEbootArmed&&ESP.restarts==0);
    CHECK(has(status(c),"\"ota_pending_revision\":2"));
    CHECK(!memcmp(ESP.flash.data()+start,good.data()+ota::kPrefix,n));
    ESP.flash[start+512]^=1;CHECK(has(call(c,"/ota-activate",std::string(1,'\x01')),"OTA_ACTIVATION_REJECTED"));CHECK(!fakeEbootArmed&&ESP.restarts==0);
    CHECK(has(call(c,"/ota-stage",good),"OTA_PREPARED_NOT_ACTIVATED"));CHECK(has(call(c,"/ota-abort",std::string(1,'\x01')),"OTA_ABORTED"));
    CHECK(has(call(c,"/ota-activate",std::string(1,'\x01')),"OTA_ACTIVATION_REJECTED"));
    CHECK(has(call(c,"/ota-stage",good),"OTA_PREPARED_NOT_ACTIVATED"));fakeEbootFail=true;
    CHECK(has(call(c,"/ota-activate",std::string(1,'\x01')),"OTA_ACTIVATION_REJECTED"));CHECK(!fakeEbootArmed&&ESP.restarts==0);fakeEbootFail=false;
    CHECK(has(call(c,"/ota-stage",good),"OTA_PREPARED_NOT_ACTIVATED"));
    CHECK(has(call(c,"/ota-activate",std::string(1,'\x01')),"OTA_ACTIVATION_ARMED"));CHECK(fakeEbootArmed&&ESP.restarts==1);
    CHECK(fakeEboot.args[0]==start&&fakeEboot.args[1]==0&&fakeEboot.args[2]==n);
    CHECK(has(call(c,"/ota-stage",good),"BOOT_OR_ACTIVATION_BLOCKED"));CHECK(ESP.restarts==1);
    CHECK(std::equal(initial.begin(),initial.begin()+start,ESP.flash.begin()));CHECK(std::equal(initial.begin()+ota::kStageEnd,initial.end(),ESP.flash.begin()+ota::kStageEnd));
    // A warm invalid RTC record latches Safe Mode; signed recovery remains available after stable AP.
    ESP.words[boot::kRtcOffset]=0;recovery::Core safe;CHECK(safe.begin(false));stable(safe);
    CHECK(has(status(safe),"SAFE_MODE"));CHECK(has(status(safe),"AP_STABLE"));
    CHECK(has(call(safe,"/ota-stage",good),"OTA_PREPARED_NOT_ACTIVATED"));
    std::printf("Signed Recovery OTA staging and activation (SDK stub): %u/%u PASS\n",checks,checks);
}
