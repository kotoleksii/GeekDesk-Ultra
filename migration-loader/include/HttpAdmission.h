#pragma once
#include "AdmissionPolicy.h"
#include <string.h>

namespace geekdesk_loader {
enum class Route { Invalid, Status, Verify, VerifyFs, FactoryRead, InstallBegin, RestoreBegin, InstallBlock, InstallPrepare, InstallActivate, InstallAbort };
struct Request { Route route = Route::Invalid; uint32_t length = 0; };
inline char lowerAscii(char c) { return c >= 'A' && c <= 'Z' ? char(c + ('a'-'A')) : c; }
inline bool headerEquals(const char* a, const char* b) {
    while (*a && *b && lowerAscii(*a) == lowerAscii(*b)) { ++a; ++b; }
    return !*a && !*b;
}
inline bool parseLength(const char* text, uint32_t& result) {
    uint32_t n = 0;
    if (!*text) return false;
    for (; *text; ++text) {
        if (*text < '0' || *text > '9') return false;
        const uint32_t digit = uint32_t(*text - '0');
        if (n > (kAppBudget - digit) / 10u) return false;
        n = n * 10u + digit;
    }
    result = n; return true;
}
inline char* findLineEnd(char* p, char* end) {
    while (end - p >= 2) { if (p[0] == '\r' && p[1] == '\n') return p; ++p; }
    return nullptr;
}
// Destructive parser of exactly one bounded CRLF-terminated header block.
// Only one request is served per connection; no chunking or pipelining.
inline Request parseRequest(char* raw, size_t size, const char* key) {
    Request bad;
    if (!raw || size < 4 || size > kMaxRequestBytes || !validApKey(key) ||
        memcmp(raw + size - 4, "\r\n\r\n", 4) != 0) return bad;
    for (size_t i = 0; i < size; ++i) {
        const unsigned char c = static_cast<unsigned char>(raw[i]);
        if ((c < 32 && c != '\r' && c != '\n') || c > 126) return bad;
        if (c == '\r' && (i+1 >= size || raw[i+1] != '\n')) return bad;
        if (c == '\n' && (!i || raw[i-1] != '\r')) return bad;
    }
    char* end = raw + size;
    char* line = raw;
    char* next = findLineEnd(line, end);
    if (!next) return bad;
    *next = '\0';
    Request req;
    if (!strcmp(line, "GET / HTTP/1.1") || !strcmp(line, "GET /status HTTP/1.1")) req.route = Route::Status;
    else if (!strcmp(line, "POST /verify HTTP/1.1")) req.route = Route::Verify;
    else if (!strcmp(line, "POST /verify-fs HTTP/1.1")) req.route = Route::VerifyFs;
    else if (!strcmp(line, "POST /factory-read HTTP/1.1")) req.route = Route::FactoryRead;
    else if (!strcmp(line, "POST /install-begin HTTP/1.1")) req.route = Route::InstallBegin;
    else if (!strcmp(line, "POST /restore-begin HTTP/1.1")) req.route = Route::RestoreBegin;
    else if (!strcmp(line, "POST /install-block HTTP/1.1")) req.route = Route::InstallBlock;
    else if (!strcmp(line, "POST /install-prepare HTTP/1.1")) req.route = Route::InstallPrepare;
    else if (!strcmp(line, "POST /install-activate HTTP/1.1")) req.route = Route::InstallActivate;
    else if (!strcmp(line, "POST /install-abort HTTP/1.1")) req.route = Route::InstallAbort;
    else return bad;
    bool hasLength = false, hasType = false, hasKey = false, hasHost = false;
    line = next + 2;
    for (;;) {
        next = findLineEnd(line, end);
        if (!next) return bad;
        if (next == line) {
            if (next + 2 != end) return bad;
            break;
        }
        *next = '\0';
        char* colon = strchr(line, ':');
        if (!colon || colon == line) return bad;
        for (char* p = line; p < colon; ++p) {
            char c = lowerAscii(*p);
            if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) return bad;
        }
        *colon = '\0';
        char* value = colon + 1;
        while (*value == ' ') ++value;
        if (headerEquals(line, "Transfer-Encoding") || headerEquals(line, "Expect") ||
            headerEquals(line, "Content-Encoding")) return bad;
        if (headerEquals(line, "Host")) {
            if (hasHost || !*value) return bad;
            hasHost = true;
        } else if (headerEquals(line, "Content-Length")) {
            if (hasLength || !parseLength(value, req.length)) return bad;
            hasLength = true;
        } else if (headerEquals(line, "Content-Type")) {
            if (hasType || strcmp(value, "application/octet-stream")) return bad;
            hasType = true;
        } else if (headerEquals(line, "X-GeekDesk-Admission")) {
            if (hasKey || !validApKey(value) || !equalBytes(reinterpret_cast<const uint8_t*>(value),
                    reinterpret_cast<const uint8_t*>(key), 32)) return bad;
            hasKey = true;
        }
        line = next + 2;
    }
    if (!hasHost) return bad;
    if (req.route == Route::Status) return (!hasLength || !req.length) && !hasType && !hasKey ? req : bad;
    if (!hasKey || !hasType || !hasLength) return bad;
    switch(req.route) {
        case Route::FactoryRead: return req.length==4 ? req : bad;
        case Route::InstallBegin: case Route::RestoreBegin: return req.length==32 ? req : bad;
        case Route::InstallBlock: return req.length>4 && req.length<=4+kSectorBytes ? req : bad;
        case Route::InstallPrepare: case Route::InstallActivate: case Route::InstallAbort: return req.length==1 ? req : bad;
        case Route::VerifyFs: return req.length==kFsBytes ? req : bad;
        case Route::Verify: return req.length>=8 ? req : bad;
        default: return bad;
    }
}
}
