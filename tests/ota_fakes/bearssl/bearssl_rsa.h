#pragma once
// Host-only ABI shim, not a test of ESP8266 BearSSL internals.
#include <openssl/rsa.h>
#include <openssl/bn.h>
#include <cstring>
#include <stdint.h>
struct br_rsa_public_key{unsigned char* n;size_t nlen;unsigned char* e;size_t elen;};
#define BR_HASH_OID_SHA256 ((const unsigned char*)"\x09\x60\x86\x48\x01\x65\x03\x04\x02\x01")
inline uint32_t host_verify(const unsigned char* sig,size_t len,const unsigned char* oid,size_t hashlen,const br_rsa_public_key* key,unsigned char* out){
    if(len!=256||hashlen!=32||std::memcmp(oid,BR_HASH_OID_SHA256,10))return 0;
    RSA* r=RSA_new();BIGNUM* n=BN_bin2bn(key->n,int(key->nlen),nullptr);BIGNUM* e=BN_bin2bn(key->e,int(key->elen),nullptr);
    if(!r||!n||!e||!RSA_set0_key(r,n,e,nullptr)){BN_free(n);BN_free(e);RSA_free(r);return 0;}
    unsigned char recovered[256];int got=RSA_public_decrypt(int(len),sig,recovered,r,RSA_PKCS1_PADDING);RSA_free(r);
    const unsigned char prefix[]={0x30,0x31,0x30,0x0d,0x06,0x09,0x60,0x86,0x48,0x01,0x65,0x03,0x04,0x02,0x01,0x05,0x00,0x04,0x20};
    if(got!=int(sizeof prefix+32)||std::memcmp(recovered,prefix,sizeof prefix))return 0;
    std::memcpy(out,recovered+sizeof prefix,32);return 1;
}
inline auto br_rsa_pkcs1_vrfy_get_default()->decltype(&host_verify){return &host_verify;}
