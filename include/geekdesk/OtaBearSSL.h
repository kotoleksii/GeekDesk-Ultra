#pragma once
#include "OtaLocal.h"
#if GD_OTA_VERIFY
#include "OtaPolicy.h"
#include <bearssl/bearssl_hash.h>
#include <bearssl/bearssl_rsa.h>
namespace geekdesk { namespace ota {
#ifdef GD_OTA_REVISION_FLOOR
static_assert(GD_OTA_REVISION_FLOOR > kFloor && GD_OTA_REVISION_FLOOR <= UINT32_MAX, "Invalid release revision floor");
constexpr uint32_t kConfiguredFloor = GD_OTA_REVISION_FLOOR;
#else
constexpr uint32_t kConfiguredFloor = kFloor;
#endif
class Crypto {
    br_sha256_context ctx_;
public:
    bool signature(const uint8_t* manifest,const uint8_t* signature){
        uint8_t modulus[256], exponent[]={1,0,1}, expected[32], actual[32];
        memcpy(modulus,GD_OTA_MODULUS,sizeof modulus);
        br_rsa_public_key key{modulus,sizeof modulus,exponent,sizeof exponent};
        br_sha256_context hash;br_sha256_init(&hash);br_sha256_update(&hash,manifest,kManifest);br_sha256_out(&hash,expected);
        const auto verify=br_rsa_pkcs1_vrfy_get_default();
        return verify&&verify(signature,kSignature,BR_HASH_OID_SHA256,32,&key,actual)==1&&equalDigest(expected,actual);
    }
    void reset(){br_sha256_init(&ctx_);}
    void update(const uint8_t* p,size_t n){br_sha256_update(&ctx_,p,n);}
    void finish(uint8_t* p){br_sha256_out(&ctx_,p);}
};
}}
#endif
