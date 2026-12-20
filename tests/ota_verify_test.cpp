#include <RecoveryCore.h>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
using namespace geekdesk;
static unsigned checks=0;
#define CHECK(x) do{assert(x);++checks;}while(0)
static std::string load(const char* p){std::ifstream f(p,std::ios::binary);assert(f);return {std::istreambuf_iterator<char>(f),std::istreambuf_iterator<char>()};}
static std::shared_ptr<FakeConnection> req(const std::string& body,size_t declared,const std::string& key=GD_RECOVERY_AUTH_KEY,const std::string& extra=""){
    pending=std::make_shared<FakeConnection>();pending->in="POST /ota-verify HTTP/1.1\r\nHost: 192.168.4.1\r\nX-GeekDesk-Recovery: "+key+"\r\nContent-Type: application/octet-stream\r\nContent-Length: "+std::to_string(declared)+"\r\n"+extra+"\r\n"+body;return pending;
}
static bool verified(recovery::Core& core,const std::string& s,size_t n){auto c=req(s,n);core.handle();CHECK(c->closed);CHECK(WiFi.serving&&WiFi.current==WIFI_AP);return c->out.find("SIGNATURE_AND_HASH_MATCH_ONLY")!=std::string::npos;}
int main(int argc,char** argv){assert(argc==4||argc==5);const auto good=load(argv[1]),other=load(argv[2]),old=load(argv[3]);assert(good.size()>ota::kPrefix+512);
    recovery::Core core;CHECK(core.begin(true));auto early=req(good,good.size());core.handle();CHECK(early->out.find("BOOT_HEALTH_BLOCKED")!=std::string::npos);for(int i=0;i<31;++i){fakeMillis+=1000;core.handle();}
    CHECK(verified(core,good,good.size()));CHECK(!verified(core,other,other.size()));CHECK(!verified(core,old,old.size()));if(argc==5){const auto wrong=load(argv[4]);CHECK(!verified(core,wrong,wrong.size()));}
    for(size_t i=0;i<ota::kPrefix;++i){auto bad=good;bad[i]^=1;CHECK(!verified(core,bad,bad.size()));}
    for(size_t i:{ota::kPrefix,ota::kPrefix+511,good.size()-1}){auto bad=good;bad[i]^=1;CHECK(!verified(core,bad,bad.size()));}
    for(size_t i:{size_t(0),size_t(47),size_t(48),size_t(303),ota::kPrefix,good.size()-1})CHECK(!verified(core,good.substr(0,i),good.size()));
    CHECK(!verified(core,good,good.size()-1));CHECK(!verified(core,good,good.size()+1));CHECK(!verified(core,good,ota::kBodyMax+1));CHECK(!verified(core,good+"x",good.size()));
    auto badAuth=req(good,good.size(),"bad");core.handle();CHECK(badAuth->out.find("REJECTED")!=std::string::npos);
    auto duplicate=req(good,good.size(),GD_RECOVERY_AUTH_KEY,"Content-Length: 1\r\n");core.handle();CHECK(duplicate->out.find("REJECTED")!=std::string::npos);
    auto chunked=req(good,good.size(),GD_RECOVERY_AUTH_KEY,"Transfer-Encoding: chunked\r\n");core.handle();CHECK(chunked->out.find("REJECTED")!=std::string::npos);
    recovery::Core a,b,c;CHECK(a.begin(true));CHECK(b.begin(false));CHECK(c.begin(false));for(int i=0;i<31;++i){fakeMillis+=1000;c.handle();}auto safe=req(good,good.size());c.handle();CHECK(safe->out.find("BOOT_HEALTH_BLOCKED")!=std::string::npos);
    std::printf("OTA Recovery / OpenSSL host bridge: %u/%u PASS\n",checks,checks);
}
