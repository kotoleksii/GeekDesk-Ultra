#include "HttpAdmission.h"
#include <openssl/evp.h>
#include <cassert>
#include <iostream>
#include <string>
#include <vector>
using namespace geekdesk_loader;
struct Sha {
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    ~Sha() { EVP_MD_CTX_free(ctx); }
    void reset() { assert(EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr)); }
    void update(const uint8_t* p, size_t n) { assert(EVP_DigestUpdate(ctx, p, n)); }
    void finish(uint8_t* out) { unsigned n; assert(EVP_DigestFinal_ex(ctx, out, &n) && n == 32); }
};
int main() {
    unsigned n = 0;
#define CHECK(x) do { assert(x); ++n; } while (false)
    Facts f{kFlashBytes,kFlashBytes,282448,2101248,20000};
    auto p = planDeployment(f,568608,kFsBytes);
    CHECK(p.valid); CHECK(p.loader.end == 282624); CHECK(p.appStage.start == 2576384);
    CHECK(p.fsStage.end == p.appStage.start); CHECK(p.fsStage.start >= p.loader.end);
    CHECK(p.appStage.end == p.fsTarget.start); CHECK(p.fsTarget.end < kEepromStart);
    CHECK(!deploymentAllowed(p));
    CHECK(!planDeployment(f,0,kFsBytes).valid); CHECK(!planDeployment(f,kAppBudget+1,kFsBytes).valid);
    CHECK(!planDeployment(f,568608,kFsBytes-1).valid); CHECK(!planDeployment(f,568608,kFsBytes+1).valid);
    f.freeSketchBytes=kFsBytes-1; CHECK(!planDeployment(f,568608,kFsBytes).valid);
    f.freeSketchBytes=kFsBytes; CHECK(!planDeployment(f,568608,kFsBytes).valid);
    f.freeSketchBytes=2101248; f.physicalFlash=0; CHECK(!planDeployment(f,568608,kFsBytes).valid); f.physicalFlash=kFlashBytes;
    f.sketchBytes=kLoaderBudget+1; CHECK(!planDeployment(f,568608,kFsBytes).valid); f.sketchBytes=282448;
    std::vector<uint8_t> data(kFsBytes, 0x55); uint8_t hash[32]; Sha h; h.reset(); h.update(data.data(),data.size()); h.finish(hash);
    Admission<Sha> a;
    CHECK(a.begin(f,kFsBytes,kFsBytes,false));
    for (size_t i=0;i<data.size();i+=512) assert(a.feed(data.data()+i,512));
    CHECK(a.finish(hash)); CHECK(!a.finish(hash));
    CHECK(a.begin(f,kFsBytes,kFsBytes,false)); CHECK(a.feed(data.data(),512)); CHECK(!a.finish(hash));
    CHECK(a.begin(f,kFsBytes,kFsBytes,false)); data[42]^=1; CHECK(a.feed(data.data(),data.size())); CHECK(!a.finish(hash)); data[42]^=1;
    CHECK(!a.begin(f,kFsBytes-1,kFsBytes-1,false)); CHECK(!a.begin(f,kFsBytes,kFsBytes+1,false));
    CHECK(a.begin(f,kFsBytes,kFsBytes)); CHECK(!a.feed(data.data(),512));
    const char* key="0123456789abcdef0123456789abcdef";
    auto parse=[&](std::string s) { std::vector<char> b(s.begin(),s.end());return parseRequest(b.data(),b.size(),key); };
    const std::string start="POST /verify-fs HTTP/1.1\r\nHost: x\r\nContent-Type: application/octet-stream\r\nX-GeekDesk-Admission: "+std::string(key)+"\r\nContent-Length: ";
    CHECK(parse(start+"1024000\r\n\r\n").route==Route::VerifyFs);
    CHECK(parse(start+"1023999\r\n\r\n").route==Route::Invalid);
    CHECK(parse(start+"1024001\r\n\r\n").route==Route::Invalid);
    CHECK(parse(start+"1024000\r\nTransfer-Encoding: chunked\r\n\r\n").route==Route::Invalid);
    CHECK(parse("POST /install HTTP/1.1\r\nHost: x\r\n\r\n").route==Route::Invalid);
    std::cout<<n<<" deployment checks passed\n";
}
