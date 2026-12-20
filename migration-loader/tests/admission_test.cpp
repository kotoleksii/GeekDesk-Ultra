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
    const char* key = "0123456789abcdef0123456789abcdef";
    auto parse = [&](std::string s) { std::vector<char> b(s.begin(), s.end()); return parseRequest(b.data(), b.size(), key); };
    const std::string start = "POST /verify HTTP/1.1\r\nHost: 192.168.4.1\r\n";
    const std::string type = "Content-Type: application/octet-stream\r\n";
    const std::string auth = std::string("X-GeekDesk-Admission: ") + key + "\r\n";
    const std::string length = "Content-Length: 8\r\n";
    const std::string end = "\r\n";
    auto valid = start + type + auth + length + end;
    CHECK(parse(valid).route == Route::Verify); CHECK(parse(valid).length == 8);
    CHECK(parse("GET /status HTTP/1.1\r\nHost: x\r\n\r\n").route == Route::Status);
    CHECK(parse("GET / HTTP/1.1\r\nHost: x\r\n\r\n").route == Route::Status);
    CHECK(parse("GET /status HTTP/1.1\r\n\r\n").route == Route::Invalid);
    CHECK(parse(start + type + length + end).route == Route::Invalid);
    CHECK(parse(start + type + auth + end).route == Route::Invalid);
    CHECK(parse(start + auth + length + end).route == Route::Invalid);
    for (auto h : {"Content-Length: 8\r\n", "content-length: 8\r\n", "Transfer-Encoding: chunked\r\n",
                   "Content-Encoding: gzip\r\n", "Expect: 100-continue\r\n", "Host: y\r\n",
                   "Content-Type: application/octet-stream\r\n", "X-GeekDesk-Admission: bad\r\n",
                   " Content-Length: 8\r\n", "X: a\n", "X: a\r", "X : a\r\n"}) {
        CHECK(parse(start + type + auth + length + h + end).route == Route::Invalid);
    }
    for (auto value : {"0", "7", "1044465", "9999999999999999999999", "+8", "-8", "8 ", "8,8"})
        CHECK(parse(start + type + auth + "Content-Length: " + value + "\r\n" + end).route == Route::Invalid);
    CHECK(parse(start + type + auth + "content-length: 1044464\r\n" + end).length == kAppBudget);
    CHECK(parse(start + type + "X-GeekDesk-Admission: 1123456789abcdef0123456789abcdef\r\n" + length + end).route == Route::Invalid);
    CHECK(parse(valid + "a").route == Route::Invalid);
    CHECK(parse(start + type + auth + length + "X: " + std::string(1024, 'a') + "\r\n" + end).route == Route::Invalid);
    CHECK(parse(valid.substr(0,valid.size()-1)).route == Route::Invalid);
    CHECK(parse("GET /status HTTP/1.1\r\nHost: x\r\nContent-Length: 8\r\n\r\n").route == Route::Invalid);
    CHECK(parse(std::string("GET /status HTTP/1.1\r\nHost: x\r\nX: ") + '\0' + "\r\n\r\n").route == Route::Invalid);
    const std::string read = "POST /factory-read HTTP/1.1\r\nHost: 192.168.4.1\r\n";
    CHECK(parse(read+type+auth+"Content-Length: 4\r\n"+end).route == Route::FactoryRead);
    CHECK(parse(read+type+"Content-Length: 4\r\n"+end).route == Route::Invalid);
    CHECK(parse(read+type+auth+length+end).route == Route::Invalid);
    CHECK(parse(read+type+auth+"Content-Length: 0\r\n"+end).route == Route::Invalid);
    CHECK(parse("GET /factory-read HTTP/1.1\r\nHost: x\r\n\r\n").route == Route::Invalid);
    for (auto route : {"/write", "/commit", "/update", "/stage", "/reboot"}) {
        CHECK(parse("POST "+std::string(route)+" HTTP/1.1\r\nHost: x\r\n"+type+auth+length+end).route == Route::Invalid);
    }
    const struct { const char* path; Route route; unsigned size; } commands[]={
        {"/install-begin",Route::InstallBegin,32},{"/restore-begin",Route::RestoreBegin,32},
        {"/install-block",Route::InstallBlock,4100},{"/install-prepare",Route::InstallPrepare,1},
        {"/install-activate",Route::InstallActivate,1},{"/install-abort",Route::InstallAbort,1}};
    for(const auto& c:commands){
        const auto prefix="POST "+std::string(c.path)+" HTTP/1.1\r\nHost: x\r\n";
        const auto len="Content-Length: "+std::to_string(c.size)+"\r\n";
        CHECK(parse(prefix+type+auth+len+end).route==c.route);
        CHECK(parse(prefix+type+len+end).route==Route::Invalid);
        CHECK(parse(prefix+type+auth+"Content-Length: 0\r\n"+end).route==Route::Invalid);
        CHECK(parse(prefix+type+auth+"Content-Length: 4101\r\n"+end).route==Route::Invalid);
    }
    Range r{}; uint32_t nextAddress = kFactoryFsStart;
    for (uint32_t i=0; i<kFactoryReadChunks; ++i) {
        CHECK(factoryReadRange(i,r)); CHECK(r.start==nextAddress);
        CHECK(r.end>r.start && r.end-r.start<=kFactoryReadChunk && r.end<=kFsEnd);
        CHECK(r.start%4096==0 && r.end%4096==0); nextAddress=r.end;
    }
    CHECK(nextAddress==kFsEnd); CHECK(!factoryReadRange(kFactoryReadChunks,r));
    CHECK(!factoryReadRange(0xffffffffu,r)); CHECK(r.start==0 && r.end==0);
    Facts f{kFlashBytes,kFlashBytes,kLoaderBudget,kAppBudget,20000};
    uint8_t data[8] = {0xe9,1,2,3,4,5,6,7}; uint8_t hash[32];
    Sha h; h.reset(); h.update(data, sizeof data); h.finish(hash);
    Admission<Sha> a;
    CHECK(!a.finish(hash)); CHECK(a.begin(f,8,8)); CHECK(a.feed(data,1)); CHECK(a.feed(data+1,7)); CHECK(a.finish(hash));
    CHECK(!a.finish(hash)); CHECK(!a.begin(f,8,7)); CHECK(!a.feed(data,8)); CHECK(!a.finish(hash));
    CHECK(a.begin(f,8,8)); CHECK(a.feed(data,7)); CHECK(!a.finish(hash));
    CHECK(a.begin(f,8,8)); CHECK(!a.feed(data,9)); CHECK(!a.finish(hash));
    CHECK(a.begin(f,8,8)); CHECK(!a.feed(nullptr,1)); CHECK(!a.finish(hash));
    CHECK(a.begin(f,8,8)); CHECK(!a.feed(data,0)); CHECK(!a.finish(hash));
    data[0]=0; CHECK(a.begin(f,8,8)); CHECK(!a.feed(data,8)); CHECK(!a.finish(hash)); data[0]=0xe9;
    data[2]^=1; CHECK(a.begin(f,8,8)); CHECK(a.feed(data,8)); CHECK(!a.finish(hash)); data[2]^=1;
    CHECK(a.begin(f,8,8)); CHECK(a.feed(data,8)); CHECK(!a.feed(data,1)); CHECK(!a.finish(hash));
    CHECK(a.begin(f,8,8)); CHECK(a.feed(data,8)); CHECK(a.finish(hash));
    f.freeSketchBytes=7; CHECK(!a.begin(f,8,8)); f.freeSketchBytes=kAppBudget;
    f.physicalFlash=0; CHECK(!a.begin(f,8,8)); f.physicalFlash=kFlashBytes;
    f.sketchBytes=kLoaderBudget+1; CHECK(!a.begin(f,8,8)); f.sketchBytes=kLoaderBudget;
    CHECK(!installationAllowed(f));
    CHECK(!expired(9,0,10)); CHECK(expired(10,0,10)); CHECK(expired(4,0xfffffffa,10)); CHECK(!expired(3,0xfffffffa,10));
    std::cout << n << " admission checks passed\n";
}
