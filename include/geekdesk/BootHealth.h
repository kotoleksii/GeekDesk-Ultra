#pragma once
#include <stdint.h>
#include <stddef.h>
namespace geekdesk { namespace boot {
constexpr uint32_t kStableMs=30000, kMaxGapMs=5000, kLimit=3;
// ESP8266 user RTC offsets are words. eboot uses the first 32 words.
constexpr uint32_t kRtcOffset=96, kMagic=0x47444242u;
struct Record { uint32_t magic,attempts,confirmed,safe,crc; };
static_assert(sizeof(Record)==20,"RTC record must have five words");
static_assert(kRtcOffset>=32 && kRtcOffset+sizeof(Record)/4<=128,"RTC region must avoid eboot");
inline uint32_t checksum(const Record& r){
    uint32_t crc=0xffffffffu;
    const uint32_t words[]={r.magic,r.attempts,r.confirmed,r.safe};
    for(auto word:words)for(unsigned i=0;i<32;++i){const uint32_t bit=(crc^word)&1u;crc=(crc>>1)^(bit?0xedb88320u:0u);word>>=1;}
    return ~crc;
}
inline bool valid(const Record& r){return r.magic==kMagic&&r.attempts>=1&&r.attempts<=kLimit&&r.confirmed<=1&&r.safe<=1&&r.crc==checksum(r)&&(r.safe||r.attempts<kLimit);}
inline bool equal(const Record& a,const Record& b){return a.magic==b.magic&&a.attempts==b.attempts&&a.confirmed==b.confirmed&&a.safe==b.safe&&a.crc==b.crc;}
enum class Cause { ColdStart, PreviousHealthy, Unconfirmed, Repeated, Latched, InvalidRtc, RtcIo };
inline const char* name(Cause c){switch(c){case Cause::ColdStart:return "COLD_START";case Cause::PreviousHealthy:return "PREVIOUS_HEALTHY";case Cause::Unconfirmed:return "UNCONFIRMED_BOOT";case Cause::Repeated:return "REPEATED_UNCONFIRMED";case Cause::Latched:return "SAFE_LATCHED";case Cause::InvalidRtc:return "RTC_INVALID";default:return "RTC_IO_ERROR";}}
// Store exposes read/write of the exact five words. No persistent Flash storage.
class Health {
    Record record_{kMagic,1,0,1,0};
    Cause cause_=Cause::RtcIo;
    bool started_=false,tracking_=false,ioOk_=false;
    uint32_t since_=0,last_=0;
    template<class Store> bool save(Store& store){
        record_.crc=checksum(record_);Record back{};
        return store.write(record_)&&store.read(back)&&valid(back)&&equal(record_,back);
    }
    void ioFailure(){record_.safe=1;record_.confirmed=0;cause_=Cause::RtcIo;ioOk_=false;tracking_=false;}
public:
    template<class Store> void begin(Store& store,bool cold){
        started_=true;tracking_=false;ioOk_=false;record_=Record{kMagic,1,0,0,0};
        Record prior{};
        if(cold)cause_=Cause::ColdStart;
        else if(!store.read(prior)){ioFailure();return;}
        else if(!valid(prior)){record_.safe=1;cause_=Cause::InvalidRtc;}
        else if(prior.safe){record_.safe=1;record_.attempts=prior.attempts;cause_=Cause::Latched;}
        else if(prior.confirmed){cause_=Cause::PreviousHealthy;}
        else {record_.attempts=prior.attempts<kLimit?prior.attempts+1:kLimit;record_.safe=record_.attempts>=kLimit;cause_=record_.safe?Cause::Repeated:Cause::Unconfirmed;}
        if(!(ioOk_=save(store)))ioFailure();
    }
    template<class Store> void observe(Store& store,bool localReady,uint32_t now){
        if(!started_||!ioOk_||record_.confirmed)return;
        if(!localReady){tracking_=false;return;}
        if(!tracking_||uint32_t(now-last_)>kMaxGapMs){tracking_=true;since_=now;last_=now;return;}
        last_=now;
        if(uint32_t(now-since_)<kStableMs)return;
        record_.confirmed=1;if(!record_.safe)record_.attempts=1;
        if(!(ioOk_=save(store)))ioFailure();
    }
    bool safe()const{return record_.safe!=0;}
    bool confirmed()const{return ioOk_&&record_.confirmed!=0;}
    bool trialAllowed()const{return started_&&confirmed()&&!safe();}
    bool rtcOk()const{return ioOk_;}
    uint32_t attempts()const{return record_.attempts;}
    Cause cause()const{return cause_;}
};
}}
