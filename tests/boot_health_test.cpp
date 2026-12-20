#include <geekdesk/BootHealth.h>
#include <cassert>
#include <cstdio>
using namespace geekdesk::boot;
static unsigned checks=0;
#define CHECK(expr) do{assert(expr);++checks;}while(0)
struct Store {Record r{};bool noRead=false,noWrite=false,corrupt=false;unsigned writes=0;
    bool read(Record& out){if(noRead)return false;out=r;return true;}
    bool write(const Record& in){if(noWrite)return false;r=in;++writes;if(corrupt)r.crc^=1;return true;}
};
static void stable(Health& h,Store& s,uint32_t start=0){for(unsigned i=0;i<=30;++i)h.observe(s,true,start+i*1000u);}
int main(){
    Store s;Health h;CHECK(!h.trialAllowed());h.begin(s,true);CHECK(h.cause()==Cause::ColdStart);CHECK(h.rtcOk());CHECK(!h.safe());CHECK(h.attempts()==1);CHECK(!h.confirmed());CHECK(valid(s.r));CHECK(s.writes==1);
    h.observe(s,true,0);h.observe(s,true,29999);CHECK(!h.confirmed()); // A gap cannot be counted as continuous observation.
    stable(h,s,30000);CHECK(h.confirmed());CHECK(h.trialAllowed());CHECK(s.writes==2);h.observe(s,true,99999);CHECK(s.writes==2);
    Health next;next.begin(s,false);CHECK(next.cause()==Cause::PreviousHealthy);CHECK(next.attempts()==1);CHECK(!next.confirmed());CHECK(!next.trialAllowed());
    Health second;second.begin(s,false);CHECK(second.cause()==Cause::Unconfirmed);CHECK(second.attempts()==2);CHECK(!second.safe());
    Health third;third.begin(s,false);CHECK(third.cause()==Cause::Repeated);CHECK(third.attempts()==3);CHECK(third.safe());stable(third,s);CHECK(third.confirmed());CHECK(!third.trialAllowed());CHECK(s.r.safe==1);CHECK(s.r.attempts==3);
    for(unsigned i=0;i<10;++i){Health latched;latched.begin(s,false);CHECK(latched.safe());CHECK(latched.cause()==Cause::Latched);CHECK(latched.attempts()==3);CHECK(!latched.trialAllowed());}
    Health cold;cold.begin(s,true);CHECK(!cold.safe());CHECK(cold.attempts()==1);CHECK(cold.cause()==Cause::ColdStart);
    // A successful second attempt clears the streak before the next reset.
    Health retry;retry.begin(s,false);CHECK(retry.attempts()==2);stable(retry,s);CHECK(retry.confirmed());CHECK(retry.attempts()==1);Health after;after.begin(s,false);CHECK(after.attempts()==1);CHECK(!after.safe());
    // Timer wrap and interrupted AP availability.
    Store wrap;Health w;w.begin(wrap,true);stable(w,wrap,0xfffffff0u);CHECK(w.confirmed());CHECK(w.trialAllowed());
    Store interrupted;Health b;b.begin(interrupted,true);for(unsigned i=0;i<20;++i)b.observe(interrupted,true,i*1000);b.observe(interrupted,false,20000);for(unsigned i=21;i<51;++i)b.observe(interrupted,true,i*1000);CHECK(!b.confirmed());b.observe(interrupted,true,51000);CHECK(b.confirmed());
    Store gap;Health g;g.begin(gap,true);g.observe(gap,true,0);g.observe(gap,true,kStableMs);CHECK(!g.confirmed());stable(g,gap,kStableMs);CHECK(g.confirmed());
    // Invalid, unreadable, torn, or failed RTC writes fail closed.
    Store invalid;Health bad;bad.begin(invalid,false);CHECK(bad.safe());CHECK(bad.cause()==Cause::InvalidRtc);CHECK(!bad.trialAllowed());CHECK(valid(invalid.r));
    Store unread;unread.noRead=true;Health u;u.begin(unread,false);CHECK(u.safe());CHECK(!u.rtcOk());CHECK(u.cause()==Cause::RtcIo);CHECK(unread.writes==0);CHECK(!u.trialAllowed());
    Store writeFail;writeFail.noWrite=true;Health f;f.begin(writeFail,true);CHECK(f.safe());CHECK(!f.rtcOk());CHECK(f.cause()==Cause::RtcIo);CHECK(!f.trialAllowed());
    Store torn;torn.corrupt=true;Health t;t.begin(torn,true);CHECK(t.safe());CHECK(!t.rtcOk());CHECK(!t.trialAllowed());
    Store later;Health l;l.begin(later,true);later.noWrite=true;stable(l,later);CHECK(l.safe());CHECK(!l.confirmed());CHECK(!l.rtcOk());CHECK(!l.trialAllowed());CHECK(l.cause()==Cause::RtcIo);
    Record r{kMagic,1,0,0,0};r.crc=checksum(r);CHECK(valid(r));r.attempts=0;r.crc=checksum(r);CHECK(!valid(r));r.attempts=3;r.crc=checksum(r);CHECK(!valid(r));r.safe=1;r.crc=checksum(r);CHECK(valid(r));r.confirmed=2;r.crc=checksum(r);CHECK(!valid(r));r.confirmed=1;r.crc=checksum(r);CHECK(valid(r));r.crc^=1;CHECK(!valid(r));
    std::printf("Boot health policy: %u/%u PASS\n",checks,checks);
}
