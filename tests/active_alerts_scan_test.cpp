#include "geekdesk/ActiveAlertsScan.h"
#include <iostream>
#include <string>
using namespace geekdesk;
static int checks=0,failures=0;
static void check(bool ok,const char* label){++checks;if(!ok){++failures;std::cout<<"FAIL: "<<label<<"\n";}else std::cout<<"PASS: "<<label<<"\n";}
static std::string alert(int oblast,const std::string& threats){
    return std::string("{\"id\":1,\"location_title\":\"Тест, \\\"лапки\\\" {x}\",\"location_oblast_uid\":")+std::to_string(oblast)+",\"alert_type\":\"air_raid\",\"alert_level\":\"red\",\"finished_at\":null"+(threats.empty()?"":",\"threats\":["+threats+"]")+"}";
}
static const char* kab="{\"id\":9,\"threat_type\":\"guided_aerial_bombs\",\"level\":\"yellow\",\"started_at\":\"x\"}";
static const char* missiles="{\"id\":8,\"threat_type\":\"unspecified_missiles\",\"level\":\"red\",\"started_at\":\"x\"}";
static std::string body(const std::string& alerts){return "{\n \"alerts\": [ "+alerts+" ],\n \"meta\": {\"last_updated_at\":\"x\",\"type\":\"full\"}\n}";}
// Feeds the body in chunks of `step` bytes to prove that chunk borders never change the answer.
static ActiveAlertsScan scan(const std::string& text,size_t step,uint16_t oblast=12){
    ActiveAlertsScan s(oblast);for(size_t i=0;i<text.size();i+=step)s.feed(text.data()+i,std::min(step,text.size()-i));s.finish();return s;
}
static bool sameForEveryChunkSize(const std::string& text,bool expectBombs,ActiveAlertsScan::Outcome outcome){
    for(size_t step=1;step<=64;step+=(step<8?1:19)){const auto s=scan(text,step);if(s.outcome()!=outcome||s.guidedBombs()!=expectBombs)return false;}
    return true;
}
int main(){
    using O=ActiveAlertsScan::Outcome;
    check(sameForEveryChunkSize(body(alert(12,kab)),true,O::Complete),"guided bombs in the chosen oblast are found, at any chunk size");
    check(sameForEveryChunkSize(body(alert(14,kab)+","+alert(12,missiles)),false,O::Complete),"guided bombs in another oblast do not count");
    check(sameForEveryChunkSize(body(alert(12,missiles)+","+alert(12,"")),false,O::Complete),"other threats and alerts without threats do not count");
    check(sameForEveryChunkSize(body(alert(14,missiles)+","+alert(12,std::string(missiles)+","+kab)),true,O::Complete),"a later alert and a later threat are still found");
    check(sameForEveryChunkSize(body(""),false,O::Complete),"an empty alert list is a complete answer without bombs");
    check(sameForEveryChunkSize(body(alert(120,kab)+","+alert(1,kab)),false,O::Complete),"uid 120 and 1 are not uid 12");
    {std::string text=body(alert(12,kab));text.resize(text.size()-20);check(scan(text,7).outcome()==O::Malformed&&!scan(text,7).guidedBombs(),"a truncated body is never a result");}
    check(scan("{\"alerts\":[{\"a\":1}",5).outcome()==O::Malformed,"a body that ends inside the array is malformed");
    check(scan("{\"alerts\":[]}}",5).outcome()==O::Malformed,"unbalanced closing brackets are malformed");
    check(scan("",5).outcome()==O::Malformed,"an empty body is malformed");
    {std::string huge="{\"id\":1,\"note\":\""+std::string(2000,'x')+"\",\"location_oblast_uid\":12}";check(scan(body(huge),64).outcome()==O::Malformed,"an alert larger than the buffer is malformed, not skipped");}
    {ActiveAlertsScan s(12);const std::string text=body(alert(12,kab));s.feed(text.data(),text.size());check(s.outcome()==O::Incomplete&&!s.guidedBombs(),"nothing is reported before finish()");}
    std::cout<<checks<<" active alerts scan checks passed\n";
    return failures?1:0;
}
