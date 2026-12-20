#pragma once
#include "OtaPolicy.h"
namespace geekdesk { namespace ota {
constexpr uint32_t kSector=4096u,kStageEnd=0x300000u;
inline uint32_t sectorRound(uint32_t n){return (n+kSector-1u)&~(kSector-1u);}
struct StageBuffer {alignas(4) uint8_t bytes[kSector];};
inline bool dioHeader(const uint8_t* p,size_t n){return n>=8&&p[0]==0xe9&&p[2]==2&&p[3]==0x40;}
// Authenticated firmware-only OTA: stage outside the running sketch and FS.
// Manifest signature is checked before the first erase; activation is separate.
template<class Backend,class Crypto> class Stage {
    Backend& io_;StageBuffer& buffer_;
    uint32_t start_=0,bytes_=0,revision_=0;uint8_t pin_[32]{};
    bool prepared_=false,armed_=false;
    bool matches(){
        if(!bytes_||!io_.authorized(start_,bytes_))return false;
        Crypto h;h.reset();alignas(4) uint8_t b[512];
        for(uint32_t pos=0;pos<sectorRound(bytes_);pos+=sizeof b){
            if(!io_.authorized(start_,bytes_)||!io_.read(start_+pos,b,sizeof b))return false;
            const uint32_t n=pos>=bytes_?0:(bytes_-pos<sizeof b?bytes_-pos:sizeof b);
            if(n)h.update(b,n);
            for(uint32_t i=n;i<sizeof b;++i)if(b[i]!=0xff)return false;
            io_.checkpoint();
        }
        uint8_t digest[32];h.finish(digest);return equalDigest(digest,pin_)&&io_.authorized(start_,bytes_);
    }
    void wipe(){volatile uint8_t* p=buffer_.bytes;for(size_t i=0;i<sizeof buffer_.bytes;++i)p[i]=0;}
public:
    Stage(Backend& io,StageBuffer& b):io_(io),buffer_(b){}
    bool prepared()const{return prepared_;}bool armed()const{return armed_;}uint32_t revision()const{return prepared_?revision_:0;}
    void abort(){if(!armed_){prepared_=false;start_=bytes_=revision_=0;memset(pin_,0,sizeof pin_);wipe();}}
    template<class Reader> bool receive(size_t body,uint32_t floor,Reader& reader,Crypto& crypto){
        if(armed_)return false;
        abort();if(body<kPrefix+kSector+8||body>kBodyMax)return false;
        uint8_t m[kManifest],sig[kSignature];
        if(!reader(m,sizeof m)||!valid(m,body,floor,2)||!reader(sig,sizeof sig)||!crypto.signature(m,sig))return false;
        const uint32_t n=be32(m+12);
        if(n<kSector+8||!io_.plan(n,start_)||!io_.authorized(start_,n))return false;
        bytes_=n;revision_=be32(m+8);memcpy(pin_,m+16,sizeof pin_);crypto.reset();
        for(uint32_t pos=0;pos<n;pos+=kSector){
            uint32_t use=n-pos<kSector?n-pos:kSector;
            if(!reader(buffer_.bytes,use)||!io_.authorized(start_,n)||
               (pos==0&&(!dioHeader(buffer_.bytes,use)||!io_.bootMatches(buffer_.bytes)))||
               (pos==kSector&&!dioHeader(buffer_.bytes,use))){abort();return false;}
            crypto.update(buffer_.bytes,use);memset(buffer_.bytes+use,0xff,kSector-use);
            if(!io_.writeSector(start_+pos,buffer_.bytes)){abort();return false;}
            io_.checkpoint();
        }
        uint8_t digest[32];crypto.finish(digest);wipe();
        if(!equalDigest(digest,pin_)||!matches()){abort();return false;}
        prepared_=true;return true;
    }
    bool activate(){
        if(armed_||!prepared_||!matches()){if(!armed_)abort();return false;}
        if(!io_.arm(start_,bytes_)){abort();return false;}
        armed_=true;return true;
    }
};
}}
