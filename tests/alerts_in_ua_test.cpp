#include "geekdesk/AlertsInUa.h"
#include <iostream>
#include <string>
#include <cstdlib>
using namespace geekdesk;
static unsigned count=0;
static void check(bool ok,const char* label){if(!ok){std::cerr<<"FAIL: "<<label<<'\n';std::exit(1);}++count;std::cout<<"PASS: "<<label<<'\n';}
static std::string map(char status='N') { std::string value(27,'N'); value[alertsInUaZaporizhzhiaUid]=status; return value; }
static AlertPoll begin(AlertService& service,uint64_t id,uint64_t now){return service.begin({Job::Alert,id,now+8000},now);}
static bool send(AlertService& service,AlertPoll poll,const AlertHttpResult& meta,const std::string& body,uint64_t now){return service.complete(poll,meta,body.data(),body.size(),now);}
int main(){
    check(classifyAlertsInUaBodyFraming(true,"27",27,false)==AlertsInUaBodyFraming::ContentLength,"matching Content-Length accepted");
    check(classifyAlertsInUaBodyFraming(true,"0027",27,false)==AlertsInUaBodyFraming::ContentLength,"decimal Content-Length with leading zeros accepted");
    check(classifyAlertsInUaBodyFraming(false,nullptr,-1,false)==AlertsInUaBodyFraming::CloseDelimited,"HTTP/1.0 body may be delimited by connection close");
    check(classifyAlertsInUaBodyFraming(false,nullptr,27,false)==AlertsInUaBodyFraming::Invalid,"missing Content-Length with inconsistent parsed size rejected");
    check(classifyAlertsInUaBodyFraming(true,"27x",27,false)==AlertsInUaBodyFraming::Invalid,"malformed Content-Length rejected");
    check(classifyAlertsInUaBodyFraming(true,"4097",4097,false)==AlertsInUaBodyFraming::Invalid,"oversized Content-Length rejected");
    check(classifyAlertsInUaBodyFraming(true,"27",27,true)==AlertsInUaBodyFraming::Invalid,"Transfer-Encoding remains rejected");
    check(validOptionalAlertsInUaToken(""),"missing optional token keeps Wi-Fi and weather available");
    check(validOptionalAlertsInUaToken("synthetic-token_123+/="),"printable Alerts.in.ua token accepted");
    check(!validOptionalAlertsInUaToken("token with spaces"),"token whitespace rejected");
    check(!validOptionalAlertsInUaToken("line\nbreak"),"token control characters rejected");
    ThreatLevel level=ThreatLevel::Red;
    check(AlertsInUaDecoder::decode(map().data(),map().size())==Observation::Clear,"UID 12 N confirms no alert");
    auto raw=map('R');check(AlertsInUaDecoder::decode(raw.data(),raw.size(),alertsInUaZaporizhzhiaUid,&level)==Observation::Active&&level==ThreatLevel::Red,"UID 12 R confirms red active alert");
    auto yellow=map('Y');check(AlertsInUaDecoder::decode(yellow.data(),yellow.size(),alertsInUaZaporizhzhiaUid,&level)==Observation::Preliminary&&level==ThreatLevel::Yellow,"UID 12 Y confirms preliminary yellow threat");
    auto partial=map('P');check(AlertsInUaDecoder::decode(partial.data(),partial.size())==Observation::Partial,"UID 12 P remains partial");
    auto blank=map(' ');check(AlertsInUaDecoder::decode(blank.data(),blank.size())==Observation::Unknown,"unassigned UID cannot be interpreted as clear");
    std::string leading="  "+map();check(AlertsInUaDecoder::decode(leading.data(),leading.size(),alertsInUaZaporizhzhiaUid)==Observation::Clear,"leading map spaces are preserved before UID lookup");
    const std::string quoted=" \r\n\""+map('R')+"\" \r\n";check(AlertsInUaDecoder::decode(quoted.data(),quoted.size(),alertsInUaZaporizhzhiaUid,&level)==Observation::Active&&level==ThreatLevel::Red,"JSON string map and legal surrounding whitespace accepted");
    check(AlertsInUaDecoder::decode("\"N\"",3)==Observation::Unknown,"missing target UID rejected");
    check(AlertsInUaDecoder::decode("\"NNNNNNNNNNNNN\\u0052\"",20)==Observation::Unknown,"escaped map symbols rejected");
    const std::string bad=map()+"X";check(AlertsInUaDecoder::decode(bad.data(),bad.size())==Observation::Unknown,"unknown map symbol invalidates response");
    const std::string trailing=map()+"\n";check(AlertsInUaDecoder::decode(trailing.data(),trailing.size())==Observation::Unknown,"raw map with extra newline rejected");
    std::string oversized(AlertsInUaDecoder::maxBody+1,'N');check(AlertsInUaDecoder::decode(oversized.data(),oversized.size())==Observation::Unknown,"oversized map rejected");
    check(AlertsInUaDecoder::decode(nullptr,1)==Observation::Unknown,"null body rejected");

    AlertService service;check(!service.hasRegion(),"alerts disabled before territory selection");
    check(!service.configure(564),"unverified city UID rejected");
    check(service.configure(12)&&service.hasRegion(),"verified Alerts.in.ua Zaporizhzhia UID enables polling");
    auto poll=begin(service,1,0);AlertHttpResult ok{true,true,true,200,true,0};
    check(poll.schedulerId==1&&send(service,poll,ok,raw,100),"complete TLS response accepted");
    check(service.view(100).state==State::Active&&service.view(100).level==ThreatLevel::Red&&service.view(100).warning,"red state and threat level retained");
    check(!service.complete(poll,ok,raw.data(),raw.size(),101),"replayed response rejected");
    poll=begin(service,2,200);auto staleCache=ok;staleCache.cacheAgeSeconds=1;
    check(!send(service,poll,staleCache,raw,201)&&service.view(201).warning&&!service.view(201).current,"cached response cannot clear or refresh active warning");
    poll=begin(service,3,300);check(send(service,poll,ok,yellow,301),"yellow state accepted");
    check(service.view(301).state==State::Preliminary&&service.view(301).level==ThreatLevel::Yellow&&service.view(301).warning,"yellow remains a preliminary threat");
    poll=begin(service,4,400);check(send(service,poll,ok,partial,401),"partial state accepted");
    check(service.view(401).state==State::Partial&&service.view(401).warning,"partial alert cannot clear a prior warning");
    poll=begin(service,5,500);check(send(service,poll,ok,map(),501),"fresh explicit N accepted");
    check(service.view(501).state==State::Clear&&!service.view(501).warning,"only fresh N clears warning");
    poll=begin(service,6,600);auto wrongStatus=ok;wrongStatus.status=403;
    check(!send(service,poll,wrongStatus,raw,601)&&!service.view(601).current,"HTTP error remains unknown");
    poll=begin(service,7,700);check(!send(service,poll,ok,raw,8700),"deadline response rejected");
    check(service.configure(0)&&!service.hasRegion(),"unselected territory disables polling");
    check(!service.configure(564),"unsupported city cannot become oblast fallback");
    service.configure(12);check(service.restoreWarning(12)&&service.view(9000).warning&&!service.view(9000).current,"persisted warning restored as stale");
    check(service.configure(0)&&!service.view(9001).warning,"changing territory clears old warning");
    std::cout<<count<<" checks passed\n";
}
