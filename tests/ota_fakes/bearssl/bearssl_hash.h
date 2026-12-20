#pragma once
// Host-only bridge: exercise target adapter with real OpenSSL SHA-256.
#include <openssl/sha.h>
typedef SHA256_CTX br_sha256_context;
inline void br_sha256_init(br_sha256_context* c){SHA256_Init(c);}
inline void br_sha256_update(br_sha256_context* c,const void* p,size_t n){SHA256_Update(c,p,n);}
inline void br_sha256_out(const br_sha256_context* c,void* out){auto copy=*c;SHA256_Final(static_cast<unsigned char*>(out),&copy);}
