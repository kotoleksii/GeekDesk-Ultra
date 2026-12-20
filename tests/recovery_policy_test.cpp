#include <geekdesk/RecoveryPolicy.h>
#include <geekdesk/SensitiveBytes.h>
#include <cassert>
#include <cstdio>
#include <string>
#include <vector>
using namespace geekdesk::recovery;
static unsigned count=0;
#define CHECK(expr) do{assert(expr);++count;}while(0)
static const char key[]="0123456789abcdef0123456789abcdef";
static std::string header(std::string path="GET /status",std::string extra="",std::string host="192.168.4.1",std::string auth=key){return path+" HTTP/1.1\r\nHost: "+host+"\r\nX-GeekDesk-Recovery: "+auth+"\r\n"+extra+"\r\n";}
static Request parsed(std::string s){std::vector<char> v(s.begin(),s.end());return parse(v.data(),v.size(),key);}
int main(){
    CHECK(canStart(true,false,4194304,4194304));CHECK(!canStart(false,false,4194304,4194304));CHECK(!canStart(true,true,4194304,4194304));CHECK(!canStart(true,false,2097152,4194304));CHECK(!canStart(true,false,4194304,2097152));
    CHECK(validKey(key));CHECK(!validKey(nullptr));CHECK(!validKey("abc"));CHECK(!validKey("0123456789ABCDEF0123456789abcdef"));CHECK(sameKey(key,key));CHECK(!sameKey(key,"1123456789abcdef0123456789abcdef"));
    CHECK(parsed(header()).route==Route::Status);CHECK(parsed(header("GET /status","Content-Length: 0\r\n")).route==Route::Status);
    CHECK(parsed(header("GET /status","Content-Length: 1\r\n")).route==Route::Invalid);CHECK(parsed(header("GET /status","","evil.test")).route==Route::Invalid);CHECK(parsed(header("GET /status","","192.168.4.1","bad")).route==Route::Invalid);
    CHECK(parsed("GET /status HTTP/1.1\r\nHost: 192.168.4.1\r\n\r\n").route==Route::Invalid);
    CHECK(parsed(header("GET /"," ")).route==Route::Invalid);CHECK(parsed(header("POST /update")).route==Route::Invalid);CHECK(parsed(header("GET /status","Host: 192.168.4.1\r\n")).route==Route::Invalid);CHECK(parsed(header("GET /status",std::string("X-GeekDesk-Recovery: ")+key+"\r\n")).route==Route::Invalid);
    for(const char* h:{"Origin: http://evil.test\r\n","Cookie: session=x\r\n","Transfer-Encoding: chunked\r\n","Content-Encoding: gzip\r\n","Expect: 100-continue\r\n","Content-Type: application/octet-stream\r\n","Content-Length: 0\r\nContent-Length: 0\r\n","Content-Length: -1\r\n","Content-Length: 99999999999999999\r\n"})CHECK(parsed(header("GET /status",h)).route==Route::Invalid);
    CHECK(parsed(header("POST /wifi-trial","Content-Length: 11\r\nContent-Type: application/octet-stream\r\n")).route==Route::Trial);CHECK(parsed(header("POST /wifi-trial","Content-Length: 97\r\nContent-Type: application/octet-stream\r\n")).length==97);
    CHECK(parsed(header("POST /wifi-trial","Content-Length: 98\r\nContent-Type: application/octet-stream\r\n")).route==Route::Invalid);CHECK(parsed(header("POST /wifi-trial","Content-Length: 10\r\nContent-Type: application/octet-stream\r\n")).route==Route::Invalid);CHECK(parsed(header("POST /wifi-trial","Content-Length: 11\r\n")).route==Route::Invalid);CHECK(parsed(header("POST /wifi-trial","Content-Type: application/octet-stream\r\n")).route==Route::Invalid);
    CHECK(parsed(header("POST /wifi-trial","Content-Length: 11\r\nContent-Type: text/plain\r\n")).route==Route::Invalid);CHECK(parsed(header("GET /status","X-Extra: "+std::string(768,'a')+"\r\n")).route==Route::Invalid);CHECK(parsed(header()+"extra").route==Route::Invalid);std::string invalid=header();invalid[2]='\0';CHECK(parsed(invalid).route==Route::Invalid);
    Credentials out{};std::vector<uint8_t> data={1,8,'A','1','2','3','4','5','6','7','8'};CHECK(decode(data.data(),data.size(),out));CHECK(!strcmp(out.ssid,"A"));CHECK(!strcmp(out.password,"12345678"));CHECK(!decode(data.data(),data.size()-1,out));CHECK(!decode(nullptr,11,out));data[0]=0;CHECK(!decode(data.data(),data.size(),out));data[0]=1;data[1]=7;CHECK(!decode(data.data(),data.size(),out));data[1]=8;data[2]=0;CHECK(!decode(data.data(),data.size(),out));data[2]='A';data[3]=255;CHECK(!decode(data.data(),data.size(),out));
    std::vector<uint8_t> max(97,'a');max[0]=32;max[1]=63;CHECK(decode(max.data(),max.size(),out));CHECK(strlen(out.ssid)==32&&strlen(out.password)==63);{geekdesk::SensitiveBytes wipe(&out,sizeof out);}CHECK(out.ssid[0]==0&&out.password[0]==0);
    CHECK(observe(false,false,1,0)==TrialResult::Pending);CHECK(observe(true,false,1,0)==TrialResult::Pending);CHECK(observe(true,true,19999,0)==TrialResult::Connected);CHECK(observe(true,true,20000,0)==TrialResult::TimedOut);CHECK(observe(false,false,20000,0)==TrialResult::TimedOut);CHECK(observe(false,false,10,0xfffffff0u)==TrialResult::Pending);CHECK(observe(false,false,20000,0xfffffff0u)==TrialResult::TimedOut);CHECK(!strcmp(resultName(TrialResult::RadioError),"RADIO_ERROR"));
    std::printf("Recovery policy: %u/%u PASS\n",count,count);
}
