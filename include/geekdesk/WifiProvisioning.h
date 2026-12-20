#pragma once
#include "RecoveryPolicy.h"
#include "SensitiveBytes.h"
namespace geekdesk { namespace provisioning {
using recovery::Credentials;
constexpr size_t kRecordSize=112;
constexpr uint32_t kConfirmMs=60000;
enum class Status { Empty, Ready, Degraded, Corrupt, IoError };
enum class Read { Missing, Ok, Invalid, IoError };
enum class Save { Saved, Unchanged, Invalid, Conflict, Blocked, Uncertain };
inline size_t bounded(const char* p,size_t n){size_t i=0;while(i<n&&p[i])++i;return i;}
inline bool valid(const Credentials& c){
    size_t s=bounded(c.ssid,sizeof c.ssid),w=bounded(c.password,sizeof c.password);
    if(s<1||s>32||w<8||w>63)return false;
    for(size_t i=0;i<s;++i)if(uint8_t(c.ssid[i])<32||uint8_t(c.ssid[i])==127)return false;
    for(size_t i=0;i<w;++i)if(uint8_t(c.password[i])<32||uint8_t(c.password[i])>126)return false;
    return true;
}
inline bool same(const Credentials& a,const Credentials& b){return valid(a)&&valid(b)&&!strcmp(a.ssid,b.ssid)&&!strcmp(a.password,b.password);}
inline uint32_t get32(const uint8_t* p){return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);}
inline void put32(uint8_t* p,uint32_t n){for(unsigned i=0;i<4;++i)p[i]=uint8_t(n>>(8*i));}
inline uint32_t crc(const uint8_t* p,size_t n){uint32_t r=0xffffffffu;while(n--){r^=*p++;for(unsigned i=0;i<8;++i)r=(r>>1)^((r&1)?0xedb88320u:0u);}return ~r;}
// Explicit byte layout: magic/version, revision, lengths, zero-padded credentials, reserved, CRC.
inline bool encode(const Credentials& c,uint32_t rev,uint8_t (&out)[kRecordSize]){
    if(!rev||!valid(c))return false;
    memset(out,0,sizeof out);memcpy(out,"GDW1",4);put32(out+4,rev);
    out[8]=uint8_t(strlen(c.ssid));out[9]=uint8_t(strlen(c.password));
    memcpy(out+10,c.ssid,out[8]);memcpy(out+42,c.password,out[9]);put32(out+108,crc(out,108));return true;
}
inline bool decode(const uint8_t (&in)[kRecordSize],Credentials& c,uint32_t& rev){
    if(memcmp(in,"GDW1",4)||!get32(in+4)||get32(in+108)!=crc(in,108)||in[8]<1||in[8]>32||in[9]<8||in[9]>63)return false;
    for(size_t i=10+in[8];i<42;++i)if(in[i])return false;
    for(size_t i=42+in[9];i<108;++i)if(in[i])return false;
    Credentials tmp{};SensitiveBytes wipe(&tmp,sizeof tmp);
    memcpy(tmp.ssid,in+10,in[8]);memcpy(tmp.password,in+42,in[9]);
    if(!valid(tmp)||strlen(tmp.ssid)!=in[8]||strlen(tmp.password)!=in[9])return false;
    c=tmp;rev=get32(in+4);return true;
}
// Backend exposes read(slot, bytes), write(slot, bytes), and writable().
// A failed write/readback is ambiguous; latch until an explicit reload.
class Journal {
    Credentials current_{};uint32_t revision_=0;Status status_=Status::IoError;bool uncertain_=false;
    void clear(){SensitiveBytes wipe(&current_,sizeof current_);}
public:
    Journal()=default;Journal(const Journal&)=delete;Journal& operator=(const Journal&)=delete;
    ~Journal(){clear();}
    Status status()const{return status_;}uint32_t revision()const{return revision_;}bool uncertain()const{return uncertain_;}
    bool usable()const{return !uncertain_&&(status_==Status::Ready||status_==Status::Degraded);}
    bool credentials(Credentials& out)const{if(!usable())return false;out=current_;return true;}
    template<class Backend> Status load(Backend& b){
        clear();revision_=0;uncertain_=false;status_=Status::IoError;
        uint8_t a[kRecordSize]{},z[kRecordSize]{};SensitiveBytes wa(a,sizeof a),wz(z,sizeof z);
        Credentials ca{},cz{};SensitiveBytes wca(&ca,sizeof ca),wcz(&cz,sizeof cz);uint32_t ra=0,rz=0;
        Read sa=b.read(0,a),sz=b.read(1,z);
        if(sa==Read::IoError||sz==Read::IoError)return status_;
        bool va=sa==Read::Ok&&decode(a,ca,ra)&&(ra&1u),vz=sz==Read::Ok&&decode(z,cz,rz)&&!(rz&1u);
        if(!va&&!vz){status_=(sa==Read::Missing&&sz==Read::Missing)?Status::Empty:Status::Corrupt;return status_;}
        if(va&&vz&&(ra>rz?ra-rz:rz-ra)!=1u){status_=Status::Corrupt;return status_;}
        bool takeA=va&&(!vz||ra>rz);current_=takeA?ca:cz;revision_=takeA?ra:rz;
        status_=(va&&vz)||(va&&ra==1&&sz==Read::Missing)?Status::Ready:Status::Degraded;return status_;
    }
    template<class Backend> Save commit(Backend& b,const Credentials& c,uint32_t expected){
        if(!valid(c))return Save::Invalid;
        if(uncertain_||!(usable()||status_==Status::Empty)||!b.writable())return Save::Blocked;
        if(expected!=revision_||revision_==UINT32_MAX)return Save::Conflict;
        if(usable()&&same(c,current_))return Save::Unchanged;
        uint32_t next=revision_+1;unsigned slot=(next&1u)?0:1;
        uint8_t bytes[kRecordSize]{},back[kRecordSize]{};SensitiveBytes w1(bytes,sizeof bytes),w2(back,sizeof back);
        if(!encode(c,next,bytes))return Save::Invalid;
        uncertain_=true;
        if(!b.write(slot,bytes)||b.read(slot,back)!=Read::Ok||memcmp(bytes,back,sizeof bytes))return Save::Uncertain;
        clear();current_=c;revision_=next;status_=Status::Ready;uncertain_=false;return Save::Saved;
    }
};
// A proposal is one-shot and bound to the exact credentials tested and expected revision.
// Caller supplies authenticated requests, exclusive ownership and real radio observations.
class Proposal {
    Credentials pending_{};uint32_t revision_=0,started_=0,passed_=0;bool active_=false,verified_=false;
public:
    Proposal()=default;Proposal(const Proposal&)=delete;Proposal& operator=(const Proposal&)=delete;
    ~Proposal(){cancel();}
    void cancel(){SensitiveBytes wipe(&pending_,sizeof pending_);active_=verified_=false;revision_=started_=passed_=0;}
    bool start(const Credentials& c,uint32_t revision,uint32_t now){cancel();if(!valid(c))return false;pending_=c;revision_=revision;started_=now;active_=true;return true;}
    // Called only with results from the matching STA trial; IP is required.
    bool observe(bool connected,bool ip,uint32_t now){
        if(!active_||verified_)return false;
        if(recovery::expired(now,started_,recovery::kTrialMs)){cancel();return false;}
        if(connected&&ip){verified_=true;passed_=now;return true;}return false;
    }
    template<class Backend> Save confirm(Journal& journal,Backend& backend,uint32_t now,bool allowed){
        if(!allowed||!active_||!verified_||recovery::expired(now,passed_,kConfirmMs)){cancel();return Save::Blocked;}
        Save result=journal.commit(backend,pending_,revision_);cancel();return result;
    }
};
}}
