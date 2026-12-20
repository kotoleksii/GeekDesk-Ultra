#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
namespace geekdesk { namespace ota {
constexpr size_t kManifest=48, kSignature=256, kPrefix=kManifest+kSignature;
constexpr size_t kImageMax=1044464, kBodyMax=kPrefix+kImageMax;
constexpr uint32_t kFloor=1, kTotalMs=60000, kIdleMs=2000;
// GDO1, role=1 (recovery-only) or 2 (unified), profile=1, reserved=0,
// revision and image length (big endian), followed by SHA-256.
inline uint32_t be32(const uint8_t* b){return (uint32_t(b[0])<<24)|(uint32_t(b[1])<<16)|(uint32_t(b[2])<<8)|b[3];}
inline bool equalDigest(const uint8_t* a,const uint8_t* b){unsigned diff=0;for(size_t i=0;i<32;++i)diff|=unsigned(a[i]^b[i]);return diff==0;}
inline bool valid(const uint8_t* m,size_t body,uint32_t floor,uint8_t role=1){
    if(!m||body<kPrefix+8||body>kBodyMax||memcmp(m,"GDO1",4)||(role!=1&&role!=2)||m[4]!=role||m[5]!=1||m[6]||m[7])return false;
    const uint32_t revision=be32(m+8),bytes=be32(m+12);
    return revision>floor&&bytes>=8&&bytes<=kImageMax&&body==kPrefix+size_t(bytes);
}
enum class Result { Rejected, Verified };
// Reader supplies exact bounded reads; Crypto verifies the manifest and hashes image bytes.
// There is intentionally no storage or activation interface.
template<class Reader,class Crypto> Result verify(size_t body,uint32_t floor,Reader& reader,Crypto& crypto,uint8_t role=1){
    uint8_t manifest[kManifest],signature[kSignature],chunk[512],digest[32];
    if(body<kPrefix+8||body>kBodyMax||!reader(manifest,sizeof manifest)||!valid(manifest,body,floor,role)||!reader(signature,sizeof signature)||!crypto.signature(manifest,signature))return Result::Rejected;
    crypto.reset();size_t remaining=body-kPrefix;bool first=true;
    while(remaining){size_t n=remaining<sizeof chunk?remaining:sizeof chunk;if(!reader(chunk,n)||(first&&chunk[0]!=0xe9))return Result::Rejected;first=false;crypto.update(chunk,n);remaining-=n;}
    crypto.finish(digest);
    return equalDigest(digest,manifest+16)?Result::Verified:Result::Rejected;
}
}}
