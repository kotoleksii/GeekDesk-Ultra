#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <bearssl/bearssl_hash.h>
#include <cstdio>
#include <eboot_command.h>
#include "HttpAdmission.h"
#include "EspInstallerBackend.h"
#include "loader_local.h"
#include "loader_image_pin.h"

// The public profile remains locked. The private build tool opts in explicitly.

namespace {
using namespace geekdesk_loader;
WiFiServer server(80);
bool serving = false;
uint32_t lastApAttempt = 0;
// Invalidate export during the same boot once an installation/restore starts.
// This is not durable across resets; keep the first export on the host.
bool factoryExportAllowed = true;
bool activationArmed = false;
const char* sessionPhase = "idle";
const char* sessionMode = "none";
#if GD_LOADER_WRITE_ENABLED == 1
constexpr const char* kStage = "8C.5";
constexpr const char* kScope = "PRIVATE_REQUEST_SCOPED";
constexpr const char* kInstallation = "NOT_APPROVED";
#else
constexpr const char* kStage = "8C.3";
constexpr const char* kScope = "SESSION_COMPILE_ONLY";
constexpr const char* kInstallation = "BLOCKED";
#endif
const char* phaseName(SessionPhase p){
    switch(p){
        case SessionPhase::Idle:return "idle";
        case SessionPhase::App:case SessionPhase::Filesystem:return "receiving";
        case SessionPhase::Staged:case SessionPhase::RestoreReady:return "staged";
        case SessionPhase::Prepared:return "prepared";
        case SessionPhase::RestoreApp:case SessionPhase::RestoreFs:return "receiving";
        default:return "failed";
    }
}
struct Sha256 {
    br_sha256_context ctx;
    void reset() { br_sha256_init(&ctx); }
    void update(const uint8_t* p, size_t n) { br_sha256_update(&ctx, p, n); }
    void finish(uint8_t* out) { br_sha256_out(&ctx, out); }
};
Facts readFacts() {
    return {ESP.getFlashChipRealSize(), ESP.getFlashChipSize(), ESP.getSketchSize(),
            ESP.getFreeSketchSpace(), ESP.getFreeHeap()};
}
void respond(WiFiClient& client, const char* code, const char* body) {
    char header[256];
    const int n = std::snprintf(header, sizeof header,
        "HTTP/1.1 %s\r\nContent-Type: application/json\r\nContent-Length: %u\r\n"
        "Cache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\n"
        "Connection: close\r\n\r\n", code, static_cast<unsigned>(strlen(body)));
    if (n > 0 && size_t(n) < sizeof header) {
        // Small response only; the SDK transport may still block.
        client.write(reinterpret_cast<const uint8_t*>(header), size_t(n));
        client.write(reinterpret_cast<const uint8_t*>(body), strlen(body));
    }
}
void status(WiFiClient& client) {
    const Facts f = readFacts();
    const auto plan = planDeployment(f, GD_PIN_BYTES, GD_FS_PIN_BYTES);
    char body[1152];
    const int n = std::snprintf(body, sizeof body,
        "{\"stage\":\"%s\",\"installation\":\"%s\","
        "\"physical_flash_bytes\":%lu,\"configured_flash_bytes\":%lu,"
        "\"sketch_bytes\":%lu,\"free_sketch_bytes\":%lu,\"free_heap_bytes\":%lu,"
        "\"flash_size_matches_candidate\":%s,\"loader_within_budget\":%s,"
        "\"app_budget_fits_reported_space\":%s,\"layout_verified\":false,"
        "\"recovery_verified\":false,\"write_enabled\":false,\"candidate_staging_fits\":%s,\"flash_chip_id\":%lu,\"flash_mode\":%u,\"linker_matches_candidate\":%s,\"installer_scope\":\"%s\",\"factory_read_scope\":\"POST_LOADER_CANDIDATE_FS_ONLY\","
        "\"flash_config_ok\":%s,\"chip_id\":%lu,\"factory_export_allowed\":%s,\"session_phase\":\"%s\",\"session_mode\":\"%s\"}",
        kStage,kInstallation,static_cast<unsigned long>(f.physicalFlash), static_cast<unsigned long>(f.configuredFlash),
        static_cast<unsigned long>(f.sketchBytes), static_cast<unsigned long>(f.freeSketchBytes),
        static_cast<unsigned long>(f.freeHeap), flashSizeMatches(f) ? "true" : "false",
        loaderWithinBudget(f) ? "true" : "false", appCapacityReported(f, kAppBudget) ? "true" : "false",
        plan.valid ? "true" : "false", static_cast<unsigned long>(ESP.getFlashChipId()),
        static_cast<unsigned>(ESP.getFlashChipMode()), linkerMatches() ? "true" : "false",kScope,
        ESP.checkFlashConfig(true)?"true":"false",static_cast<unsigned long>(ESP.getChipId()),
        factoryExportAllowed?"true":"false",sessionPhase,sessionMode);
    if (n > 0 && size_t(n) < sizeof body) respond(client, "200 OK", body);
}
bool readChunk(WiFiClient& client, uint8_t* buf, size_t count, uint32_t start, uint32_t& last) {
    size_t received = 0;
    while (received < count) {
        const uint32_t now = millis();
        if (expired(now, start, kRequestMs) || expired(now, last, kIdleMs)) return false;
        const int available = client.available();
        if (available > 0) {
            size_t need = count - received;
            if (size_t(available) < need) need = size_t(available);
            const int n = client.read(buf + received, need);
            if (n <= 0 || size_t(n) > need) return false;
            received += size_t(n); last = millis();
        } else if (!client.connected()) return false;
        delay(0);
    }
    return !expired(millis(), start, kRequestMs);
}
// Read-only export of fixed blocks; a post-Loader capture is not a factory backup.
void factoryRead(WiFiClient& client, uint32_t start, uint32_t& last) {
    uint8_t index[4];
    if (!readChunk(client, index, sizeof index, start, last)) return;
    const uint32_t i = uint32_t(index[0]) | (uint32_t(index[1]) << 8) |
                       (uint32_t(index[2]) << 16) | (uint32_t(index[3]) << 24);
    Range r{};
    const Facts f = readFacts();
    if (!factoryExportAllowed || !factoryReadRange(i, r) || !flashSizeMatches(f) || !loaderWithinBudget(f) ||
        !linkerMatches() || !ESP.checkFlashConfig(true)) {
        respond(client, "409 Conflict", "{\"factory_read\":\"BLOCKED\"}"); return;
    }
    char header[256];
    const int n = std::snprintf(header, sizeof header,
        "HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nContent-Length: %lu\r\n"
        "Cache-Control: no-store\r\nConnection: close\r\n\r\n",
        static_cast<unsigned long>(r.end - r.start));
    if (n <= 0 || size_t(n) >= sizeof header) return;
    client.setTimeout(kIdleMs);
    if (client.write(reinterpret_cast<const uint8_t*>(header), size_t(n)) != size_t(n)) return;
    alignas(4) uint8_t block[512];
    for (uint32_t pos = r.start; pos < r.end; pos += sizeof block) {
        if (expired(millis(), start, kRequestMs) || !client.connected() ||
            !ESP.flashRead(pos, reinterpret_cast<uint32_t*>(block), sizeof block)) break;
        const size_t sent = client.write(block, sizeof block);
        volatile uint8_t* wipe = block;
        for (size_t j = 0; j < sizeof block; ++j) wipe[j] = 0;
        if (sent != sizeof block) break;
        delay(0);
    }
    volatile uint8_t* wipe = block;
    for (size_t j = 0; j < sizeof block; ++j) wipe[j] = 0;
}
// Only a future separately qualified build may arm the bootloader. No reset
// is scheduled unless the exact prepared image is rechecked and RTC readback matches.
bool armCopy(const CopyProposal& p) {
    if (!writeEnabled() || p.destination != 0 || !p.bytes ||
        p.source % kSectorBytes || p.source < roundSector(p.bytes) ||
        p.source >= kFsStart || roundSector(p.bytes) > kFsStart-p.source) return false;
    eboot_command command{}; command.action=ACTION_COPY_RAW;
    command.args[0]=p.source;command.args[1]=p.destination;command.args[2]=p.bytes;
    eboot_command_write(&command);
    eboot_command check{};
    if (eboot_command_read(&check)!=0 || check.action!=ACTION_COPY_RAW ||
        check.args[0]!=p.source || check.args[1]!=p.destination || check.args[2]!=p.bytes) {
        eboot_command_clear();return false;
    }
    return true;
}
bool installRoute(Route r) {
    return r==Route::InstallBegin||r==Route::RestoreBegin||r==Route::InstallBlock||
        r==Route::InstallPrepare||r==Route::InstallActivate||r==Route::InstallAbort;
}
void handleInstall(WiFiClient& client,const Request& req,uint32_t start,uint32_t& last){
    // parseRequest already validated the exact admission key and request framing.
    ScopedWriteRequest scope;
    if(!writeEnabled()||activationArmed){respond(client,"409 Conflict","{\"installation\":\"BLOCKED\"}");return;}
    static SectorBuffer sector;
    static EspInstallerBackend backend(planDeployment(readFacts(),GD_PIN_BYTES,GD_FS_PIN_BYTES),GD_PIN_BYTES);
    static InstallSession<EspInstallerBackend,Sha256> session(backend,sector);
    struct Body { uint8_t bytes[kSectorBytes+4]; void wipe(){volatile uint8_t*p=bytes;for(size_t i=0;i<sizeof bytes;++i)p[i]=0;} };
    static Body body;
    if(req.length>sizeof body.bytes||!readChunk(client,body.bytes,req.length,start,last)){
        session.abort();sessionPhase=phaseName(session.phase());body.wipe();return;
    }
    bool ok=false,activate=false;
    switch(req.route){
        case Route::InstallBegin:
            if(factoryExportAllowed && ESP.getFreeHeap()>=12000u){
                ok=session.begin(readFacts(),GD_PIN_BYTES,GD_PIN_SHA256,GD_FS_PIN_SHA256,body.bytes);
                if(ok)sessionMode="install";
            }break;
        case Route::RestoreBegin:
            if(ESP.getFreeHeap()>=12000u&&(session.phase()==SessionPhase::Idle||session.phase()==SessionPhase::Failed)){
                backend.restoreMode();ok=session.beginRestore(readFacts(),body.bytes);if(ok)sessionMode="restore";
            }break;
        case Route::InstallBlock:{const auto*p=body.bytes;uint32_t offset=uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);ok=session.block(offset,p+4,req.length-4);break;}
        case Route::InstallPrepare:if(body.bytes[0]==1)ok=session.prepare();break;
        case Route::InstallActivate:{CopyProposal p{};if(body.bytes[0]==1&&session.verifyPrepared(p))ok=activate=armCopy(p);break;}
        case Route::InstallAbort:if(body.bytes[0]==1){session.abort();ok=true;}break;
        default:break;
    }
    if(req.route==Route::InstallBegin||req.route==Route::RestoreBegin)factoryExportAllowed=false;
    body.wipe();
    if(!ok)session.abort();
    if(activate)activationArmed=true;
    sessionPhase=activationArmed?"activation_armed":phaseName(session.phase());
    respond(client,ok?"200 OK":"409 Conflict",ok?"{\"session\":\"OK\"}":"{\"session\":\"FAILED\"}");
    if(activate){client.stop();ESP.restart();}
}
struct HeaderBuffer {
    char bytes[kMaxRequestBytes];
    ~HeaderBuffer() { volatile char* p = bytes; for (size_t i = 0; i < sizeof bytes; ++i) p[i] = 0; }
};
void handle(WiFiClient& client) {
    const uint32_t start = millis(); uint32_t last = start;
    HeaderBuffer header; auto& raw = header.bytes; size_t count = 0;
    do {
        if (count == sizeof raw || !readChunk(client, reinterpret_cast<uint8_t*>(raw + count), 1, start, last)) return;
        ++count;
    } while (count < 4 || memcmp(raw + count - 4, "\r\n\r\n", 4));
    const Request req = parseRequest(raw, count, GD_LOADER_ADMISSION_KEY);
    if (req.route == Route::Status) { status(client); return; }
    if (req.route == Route::FactoryRead) { factoryRead(client, start, last); return; }
    if (installRoute(req.route)) { handleInstall(client,req,start,last); return; }
    Admission<Sha256> check;
    const bool fs = req.route == Route::VerifyFs;
    if ((req.route != Route::Verify && !fs) ||
        !check.begin(readFacts(), fs ? GD_FS_PIN_BYTES : GD_PIN_BYTES, req.length, !fs)) {
        respond(client, "400 Bad Request", "{\"admission\":\"REJECTED\",\"installation\":\"BLOCKED\"}"); return;
    }
    uint8_t buf[512]; uint32_t remaining = req.length;
    while (remaining) {
        const size_t n = remaining < sizeof buf ? remaining : sizeof buf;
        if (!readChunk(client, buf, n, start, last) || !check.feed(buf, n)) return;
        remaining -= n;
    }
    // Content-Length frames a single body; never interpret a second request.
    const bool match = check.finish(fs ? GD_FS_PIN_SHA256 : GD_PIN_SHA256);
    respond(client, match ? "200 OK" : "422 Unprocessable Content", match ?
        "{\"admission\":\"PIN_MATCH_ONLY\",\"installation\":\"BLOCKED\"}" :
        "{\"admission\":\"REJECTED\",\"installation\":\"BLOCKED\"}");
}
}
// Instantiate against the SDK backend in the target translation unit.
// Unreachable writer methods may be removed by the linker.
template class geekdesk_loader::Installer<geekdesk_loader::EspInstallerBackend, Sha256>;
template class geekdesk_loader::InstallSession<geekdesk_loader::EspInstallerBackend, Sha256>;
// Retry a failed AP start without writing Wi-Fi credentials to Flash.
void startLoaderAp() {
    lastApAttempt=millis();server.stop();serving=false;
    if (!validApKey(GD_LOADER_AP_KEY) || !validApKey(GD_LOADER_ADMISSION_KEY)) return;
    WiFi.mode(WIFI_OFF);
    if (!WiFi.mode(WIFI_AP) ||
        !WiFi.softAPConfig(IPAddress(192,168,4,1),IPAddress(192,168,4,1),IPAddress(255,255,255,0)) ||
        !WiFi.softAP("GeekDesk-Setup", GD_LOADER_AP_KEY, 1, false, 1) ||
        WiFi.getMode()!=WIFI_AP || WiFi.softAPIP()!=IPAddress(192,168,4,1)) { WiFi.mode(WIFI_OFF); return; }
    server.begin();serving=true;
}
void setup() {
    WiFi.persistent(false);
    WiFi.setAutoReconnect(false);
    startLoaderAp();
}
void loop() {
    if(serving && (WiFi.getMode()!=WIFI_AP || WiFi.softAPIP()!=IPAddress(192,168,4,1))){
        server.stop();serving=false;lastApAttempt=millis();
    }
    if(!serving && expired(millis(),lastApAttempt,2000u))startLoaderAp();
    if (serving) {
        WiFiClient client = server.accept();
        if (client) { handle(client); client.stop(); }
    }
    delay(1);
}
