#pragma once
#ifdef ARDUINO_ARCH_ESP8266
#include "LittleFsStateStore.h"
#include "Runtime.h"
#include "Diagnostics.h"
#include "DiagnosticsPage.h"
#include "LocalAdminStatusPayload.h"
#include "SensitiveBytes.h"
#include "WifiDiagnostics.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include <ESP8266WiFi.h>
#include <LittleFS.h>
#include <WiFiServerSecureBearSSL.h>
#include <WiFiClientSecureBearSSL.h>
#include <new>
#include <strings.h>

namespace geekdesk {
class LocalAdmin {
    void releaseTlsCredentials() {
        server_.setRSACert(nullptr, nullptr);
        delete chain_; chain_ = nullptr;
        delete key_; key_ = nullptr;
    }
    struct CredentialLease {
        LocalAdmin& owner;
        explicit CredentialLease(LocalAdmin& value) : owner(value) {}
        ~CredentialLease() { owner.releaseTlsCredentials(); }
    };
public:
    enum class StartError : uint8_t {
        None = 0,
        CertificateMissing = 1,
        PrivateKeyMissing = 2,
        InvalidFileSize = 3,
        CertificateParse = 4,
        PrivateKeyParse = 5,
        TlsVersion = 6
    };
    static constexpr uint32_t maximumTransactionMs = 5000;
    static constexpr uint16_t httpsPort = 443;
    static constexpr uint32_t minimumFreeHeap = 14880, minimumFreeBlock = 6000;
    // Browsers open several parallel connections; every queued one holds heap that alert polls need.
    static constexpr uint8_t pendingConnectionLimit = 1;
    LocalAdmin(Runtime& runtime, SettingsController& settings, LittleFsStateStore& storage, const WifiDiagnostics& wifi,
               const RuntimeDiagnostics& diagnostics)
        : runtime_(runtime), settings_(settings), storage_(storage), wifi_(wifi), diagnostics_(diagnostics), server_(httpsPort), serverSessions_(1) {}

    bool begin() {
        startError_ = StartError::None;
        // Check only file presence and size at boot; parsing TLS objects here
        // fragments the same heap needed by the upstream TLS clients.
        if (!validateTlsFiles()) return false;
        token(csrfToken_, sizeof(csrfToken_));
        server_.setBufferSizes(4096, 1024);
        server_.setSecureTimeout(maximumTransactionMs);
        if (!server_.setSSLVersion(BR_TLS12, BR_TLS12)) {
            SensitiveBytes wipeCsrf(csrfToken_, sizeof(csrfToken_));
            startError_ = StartError::TlsVersion;
            return false;
        }
        if (serverSessions_.size()) server_.setCache(&serverSessions_);
        server_.begin(httpsPort, pendingConnectionLimit);
        active_ = true;
        return true;
    }

    bool active() const { return active_; }
    StartError startError() const { return startError_; }

    void handle() {
        // TLS record buffers come from the shared static arena; see patch_esp8266_core.py.
        if (!active_ || WiFi.status() != WL_CONNECTED || !server_.hasClient()) return;
        if (ESP.getFreeHeap() < minimumFreeHeap || ESP.getMaxFreeBlockSize() < minimumFreeBlock) {
            // Leaving the connection queued keeps its heap pinned and starves the alert polls.
            WiFiClient waiting = static_cast<WiFiServer&>(server_).accept();
            waiting.stop(1);
            return;
        }
        const uint32_t transactionStarted=millis();
        transactionDeadline_ = millis() + maximumTransactionMs;
        // Keep certificate and key allocations only for the accepted TLS transaction.
        if (!loadTlsCredentials()) {
            WiFiClient pending = static_cast<WiFiServer&>(server_).accept();
            pending.stop(1);
            Serial.printf_P(PSTR("LocalAdmin: TLS request rejected reason=%u\n"), unsigned(startError_));
            return;
        }
        setServerCertificate();
        CredentialLease credentials(*this);
        BearSSL::WiFiClientSecure client = server_.accept();
        if (!client) return;
        client.setTimeout(1000);
        client.setNoDelay(true);
        // The server applies its absolute handshake deadline before constructing this client.
        if (!client.connected() || expired(transactionDeadline_, millis()) ||
            !sameSubnet(client.remoteIP(), WiFi.localIP(), WiFi.subnetMask())) { client.stop(1); return; }
        const uint32_t requestBudget = remainingMs();
        if (!requestBudget) { client.stop(1); return; }
        client.setRequestTimeout(requestBudget);

        request_ = Request{};
        SensitiveBytes wipeBody(request_.body, sizeof(request_.body));
        SensitiveBytes wipeCsrf(request_.csrf, sizeof(request_.csrf));
        const uint32_t requestStarted=millis();
        if (!readRequest(client)) {
            if(!std::strcmp(request_.method,"POST")&&!std::strcmp(request_.path,"/api/settings"))
                Serial.printf_P(PSTR("LocalAdmin POST settings: request rejected after %lu ms\n"),static_cast<unsigned long>(millis()-requestStarted));
            client.clearRequestTimeout(); client.stop(1); return;
        }
        const bool settingsPost=!std::strcmp(request_.method,"POST")&&!std::strcmp(request_.path,"/api/settings");
        responseStatus_=0;responseBytes_=0;responseWriteComplete_=true;
        const uint32_t dispatchStarted=millis();
        dispatch(client);
        if(settingsPost)Serial.printf_P(PSTR("LocalAdmin POST settings response: status=%u bytes=%lu complete=%u dispatch=%lu ms\n"),
            unsigned(responseStatus_),static_cast<unsigned long>(responseBytes_),unsigned(responseWriteComplete_),
            static_cast<unsigned long>(millis()-dispatchStarted));
        uint32_t wait = remainingMs();
        if (wait > 1000) wait = 1000;
        client.clearRequestTimeout();
        const uint32_t closeBudget=wait?wait:1;
        client.setTimeout(closeBudget);
        // stop() performs its own bounded flush; a separate flush here doubles ACK wait time.
        const uint32_t closeStarted=millis();
        client.stop(closeBudget);
        if(settingsPost)Serial.printf_P(PSTR("LocalAdmin POST settings close: %lu ms total=%lu ms\n"),
            static_cast<unsigned long>(millis()-closeStarted),static_cast<unsigned long>(millis()-transactionStarted));
    }

private:
    bool validateTlsFiles() {
        File certificate = LittleFS.open("/admin.crt.pem", "r");
        if (!certificate) { startError_ = StartError::CertificateMissing; return false; }
        File privateKey = LittleFS.open("/admin.key.pem", "r");
        if (!privateKey) {
            certificate.close(); startError_ = StartError::PrivateKeyMissing; return false;
        }
        const size_t certificateSize = certificate.size();
        const size_t privateKeySize = privateKey.size();
        certificate.close(); privateKey.close();
        if (!certificateSize || !privateKeySize || certificateSize > 4096 || privateKeySize > 4096) {
            startError_ = StartError::InvalidFileSize;
            return false;
        }
        return true;
    }

    bool loadTlsCredentials() {
        if (chain_ && key_) return true;
        File certificate = LittleFS.open("/admin.crt.pem", "r");
        if (!certificate) { startError_ = StartError::CertificateMissing; return false; }
        File privateKey = LittleFS.open("/admin.key.pem", "r");
        if (!privateKey) {
            certificate.close(); startError_ = StartError::PrivateKeyMissing; return false;
        }
        const size_t certificateSize = certificate.size();
        const size_t privateKeySize = privateKey.size();
        if (!certificateSize || !privateKeySize || certificateSize > 4096 || privateKeySize > 4096) {
            certificate.close(); privateKey.close();
            startError_ = StartError::InvalidFileSize;
            return false;
        }
        chain_ = new (std::nothrow) BearSSL::X509List(certificate, certificateSize);
        key_ = new (std::nothrow) BearSSL::PrivateKey(privateKey, privateKeySize);
        certificate.close(); privateKey.close();
        if (!chain_ || !chain_->getCount()) {
            releaseTlsCredentials(); startError_ = StartError::CertificateParse; return false;
        }
        if (!key_ || (!key_->isRSA() && !key_->isEC())) {
            releaseTlsCredentials(); startError_ = StartError::PrivateKeyParse; return false;
        }
        return true;
    }

    void setServerCertificate() {
        if (key_->isRSA()) server_.setRSACert(chain_, key_);
        else server_.setECCert(chain_, BR_KEYTYPE_KEYX | BR_KEYTYPE_SIGN, key_);
    }

    struct Request {
        char method[8]{};
        char path[96]{};
        char host[96]{};
        char origin[128]{};
        char csrf[64]{};
        char contentType[48]{};
        char body[1025]{};
        size_t bodyLength = 0;
        bool hasContentLength = false;
    };

    static bool equalSecret(const char* a, size_t aLength, const char* b, size_t bLength) {
        const size_t length = aLength > bLength ? aLength : bLength;
        uint8_t difference = uint8_t(aLength ^ bLength);
        for (size_t i = 0; i < length; ++i) {
            const uint8_t av = i < aLength ? uint8_t(a[i]) : 0;
            const uint8_t bv = i < bLength ? uint8_t(b[i]) : 0;
            difference |= uint8_t(av ^ bv);
        }
        return difference == 0;
    }

    static void token(char* out, size_t capacity) {
        if (capacity < 33) return;
        for (unsigned i = 0; i < 4; ++i)
            std::snprintf(out + i * 8, capacity - i * 8, "%08lx", static_cast<unsigned long>(ESP.random()));
        out[32] = 0;
    }

    static bool sameSubnet(const IPAddress& remote, const IPAddress& local, const IPAddress& mask) {
        bool haveLocal = false, haveMask = false;
        for (unsigned i = 0; i < 4; ++i) {
            haveLocal = haveLocal || local[i] != 0;
            haveMask = haveMask || mask[i] != 0;
            if ((remote[i] & mask[i]) != (local[i] & mask[i])) return false;
        }
        return haveLocal && haveMask;
    }

    static bool expired(uint32_t deadline, uint32_t now) { return int32_t(now - deadline) >= 0; }
    uint32_t remainingMs() const {
        const int32_t remaining = int32_t(transactionDeadline_ - millis());
        return remaining > 0 ? uint32_t(remaining) : 0;
    }

    bool readLine(BearSSL::WiFiClientSecure& client, char* output, size_t capacity, uint32_t deadline, size_t& total) {
        size_t used = 0;
        while (!expired(deadline, millis())) {
            if (client.available() > 0) {
                const int value = client.read();
                if (value < 0) return false;
                ++total;
                if (total > 1536) return false;
                if (value == '\n') { output[used] = 0; return true; }
                if (value == '\r') continue;
                if (value < 32 || value > 126 || used + 1 >= capacity) return false;
                output[used++] = char(value);
            } else {
                if (!client.connected()) return false;
                delay(1);
            }
        }
        return false;
    }

    bool readRequest(BearSSL::WiFiClientSecure& client) {
        const uint32_t deadline = transactionDeadline_;
        char line[192]; size_t total = 0;
        SensitiveBytes wipeLine(line, sizeof(line));
        if (!readLine(client, line, sizeof(line), deadline, total)) return false;
        char* first = std::strchr(line, ' ');
        if (!first) return false;
        *first++ = 0;
        char* second = std::strchr(first, ' ');
        if (!second) return false;
        *second++ = 0;
        if (std::strcmp(second, "HTTP/1.1") && std::strcmp(second, "HTTP/1.0")) return false;
        if (std::strlen(line) >= sizeof(request_.method) || std::strlen(first) >= sizeof(request_.path) || std::strchr(first, '?')) return false;
        std::strcpy(request_.method, line); std::strcpy(request_.path, first);

        bool seenHost = false, seenOrigin = false, seenCsrf = false;
        bool seenType = false, seenLength = false, seenTransfer = false;
        bool headerEnd = false;
        for (unsigned count = 0; count < 32; ++count) {
            if (!readLine(client, line, sizeof(line), deadline, total)) return false;
            if (!line[0]) { headerEnd = true; break; }
            char* colon = std::strchr(line, ':');
            if (!colon) return false;
            *colon++ = 0;
            while (*colon == ' ' || *colon == '\t') ++colon;
            const size_t n = std::strlen(colon);
            if (strncasecmp(line, "Host", 4) == 0 && line[4] == 0) {
                if (seenHost || n >= sizeof(request_.host)) return false;
                std::strcpy(request_.host, colon); seenHost = true;
            } else if (strncasecmp(line, "Origin", 6) == 0 && line[6] == 0) {
                if (seenOrigin || n >= sizeof(request_.origin)) return false;
                std::strcpy(request_.origin, colon); seenOrigin = true;
            } else if (strncasecmp(line, "X-CSRF-Token", 12) == 0 && line[12] == 0) {
                if (seenCsrf || n >= sizeof(request_.csrf)) return false;
                std::strcpy(request_.csrf, colon); seenCsrf = true;
            } else if (strncasecmp(line, "Content-Type", 12) == 0 && line[12] == 0) {
                if (seenType || n >= sizeof(request_.contentType)) return false;
                std::strcpy(request_.contentType, colon); seenType = true;
            } else if (strncasecmp(line, "Content-Length", 14) == 0 && line[14] == 0) {
                if (seenLength || !parseLength(colon, request_.bodyLength) || request_.bodyLength > sizeof(request_.body) - 1) return false;
                request_.hasContentLength = true; seenLength = true;
            } else if (strncasecmp(line, "Transfer-Encoding", 17) == 0 && line[17] == 0) {
                seenTransfer = true;
            }
        }
        if (!headerEnd || !request_.host[0] || seenTransfer || !normalizeHost()) return false;
        if (!std::strcmp(request_.method, "GET")) return !request_.bodyLength;
        if (std::strcmp(request_.method, "POST") || !request_.hasContentLength || !request_.bodyLength) return false;
        size_t read = 0;
        while (read < request_.bodyLength && !expired(deadline, millis())) {
            const int available = client.available();
            if (available > 0) {
                const size_t remaining = request_.bodyLength - read;
                const size_t count = available < int(remaining) ? size_t(available) : remaining;
                const int n = client.read(reinterpret_cast<uint8_t*>(request_.body + read), count);
                if (n <= 0) return false;
                read += size_t(n);
            } else {
                if (!client.connected()) return false;
                delay(1);
            }
        }
        if (read != request_.bodyLength) return false;
        request_.body[read] = 0;
        return true;
    }

    static bool parseLength(const char* text, size_t& value) {
        if (!text || !*text) return false;
        size_t result = 0;
        for (const char* p = text; *p; ++p) {
            if (*p < '0' || *p > '9') return false;
            if (result > 1024) return false;
            result = result * 10 + size_t(*p - '0');
            if (result > 1024) return false;
        }
        value = result;
        return true;
    }

    bool sameOrigin() const {
        char expected[sizeof(request_.origin)];
        int n = std::snprintf(expected, sizeof(expected), "https://%s", request_.host);
        if (n <= 0 || size_t(n) >= sizeof(expected)) return false;
        if (!std::strcmp(expected, request_.origin)) return true;
        n = std::snprintf(expected, sizeof(expected), "https://%s:443", request_.host);
        return n > 0 && size_t(n) < sizeof(expected) && std::strcmp(expected, request_.origin) == 0;
    }

    bool normalizeHost() {
        const IPAddress ip = WiFi.localIP();
        if (!(ip[0] | ip[1] | ip[2] | ip[3])) return false;
        char expected[24];
        const int n = std::snprintf(expected, sizeof(expected), "%u.%u.%u.%u",
                                    unsigned(ip[0]), unsigned(ip[1]), unsigned(ip[2]), unsigned(ip[3]));
        if (n <= 0 || size_t(n) >= sizeof(expected)) return false;
        if (!std::strcmp(request_.host, expected)) return true;
        char explicitPort[30];
        const int portLength = std::snprintf(explicitPort, sizeof(explicitPort), "%s:443", expected);
        if (portLength <= 0 || size_t(portLength) >= sizeof(explicitPort) ||
            std::strcmp(request_.host, explicitPort)) return false;
        std::strcpy(request_.host, expected);
        return true;
    }

    bool csrf() const {
        return request_.csrf[0] && equalSecret(request_.csrf, std::strlen(request_.csrf), csrfToken_, std::strlen(csrfToken_));
    }

    static const char* reason(int status) {
        switch (status) {
            case 200: return "OK"; case 400: return "Bad Request"; case 401: return "Unauthorized";
            case 403: return "Forbidden"; case 404: return "Not Found"; case 405: return "Method Not Allowed";
            case 409: return "Conflict"; case 413: return "Payload Too Large"; case 429: return "Too Many Requests";
            case 500: return "Internal Server Error"; case 503: return "Service Unavailable"; default: return "Error";
        }
    }

    bool writeAll(BearSSL::WiFiClientSecure& client, const uint8_t* bytes, size_t length) {
        size_t sent = 0; const uint32_t deadline = millis() + 1200;
        while (sent < length && !expired(deadline, millis()) && !expired(transactionDeadline_, millis())) {
            const size_t n = client.write(bytes + sent, length - sent);
            if (n) {sent += n;responseBytes_+=uint32_t(n);} else delay(1);
        }
        if(sent!=length)responseWriteComplete_=false;
        return sent == length;
    }

    __attribute__((noinline)) bool headers(BearSSL::WiFiClientSecure& client, int status, const char* mime, size_t length) {
        responseStatus_=uint16_t(status);
        char output[localAdminHeaderCapacity];
        SensitiveBytes wipeOutput(output, sizeof(output));
        const int n = std::snprintf(output, sizeof(output),
            "HTTP/1.1 %d %s\r\nContent-Type: %s\r\nContent-Length: %lu\r\nConnection: close\r\n"
            "Cache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\nX-Frame-Options: DENY\r\n"
            "Referrer-Policy: no-referrer\r\nContent-Security-Policy: default-src 'self'; style-src 'self' 'unsafe-inline'; "
            "script-src 'self' 'unsafe-inline'; img-src 'self'; connect-src 'self'; form-action 'self'; frame-ancestors 'none'; base-uri 'none'\r\n\r\n",
            status, reason(status), mime, static_cast<unsigned long>(length));
        return n > 0 && size_t(n) < sizeof(output) && writeAll(client, reinterpret_cast<const uint8_t*>(output), size_t(n));
    }

    void sendText(BearSSL::WiFiClientSecure& client, int status, const char* mime, const char* body) {
        const size_t length = std::strlen(body);
        if (headers(client, status, mime, length)) writeAll(client, reinterpret_cast<const uint8_t*>(body), length);
    }

    void sendFlashText(BearSSL::WiFiClientSecure& client, int status, const char* mime, PGM_P body) {
        const size_t length = strlen_P(body);
        if (!headers(client, status, mime, length)) return;
        uint8_t chunk[192];
        size_t sent = 0;
        while (sent < length && !expired(transactionDeadline_, millis())) {
            size_t count = length - sent;
            if (count > sizeof(chunk)) count = sizeof(chunk);
            memcpy_P(chunk, body + sent, count);
            if (!writeAll(client, chunk, count)) break;
            sent += count;
        }
    }

    // Sends serialized JSON in small pieces so the whole body never sits on the 4096-byte loop stack.
    class JsonChunks {
    public:
        JsonChunks(LocalAdmin& owner, BearSSL::WiFiClientSecure& client) : owner_(owner), client_(client) {}
        ~JsonChunks() { SensitiveBytes wipe(buffer_, sizeof(buffer_)); }
        size_t write(uint8_t value) {
            if (failed_) return 0;
            buffer_[used_++] = value;
            if (used_ == sizeof(buffer_)) flush();
            return failed_ ? 0 : 1;
        }
        size_t write(const uint8_t* bytes, size_t length) {
            size_t written = 0;
            while (written < length && write(bytes[written])) ++written;
            return written;
        }
        bool flush() {
            if (!failed_ && used_ && !owner_.writeAll(client_, buffer_, used_)) failed_ = true;
            used_ = 0;
            return !failed_;
        }
    private:
        LocalAdmin& owner_;
        BearSSL::WiFiClientSecure& client_;
        uint8_t buffer_[192];
        size_t used_ = 0;
        bool failed_ = false;
    };

    __attribute__((noinline)) void sendJsonBody(BearSSL::WiFiClientSecure& client, const JsonDocument& document, size_t length) {
        JsonChunks output(*this, client);
        const size_t written = serializeJson(document, output);
        if (!output.flush() || written != length) responseWriteComplete_ = false;
    }

    void sendJson(BearSSL::WiFiClientSecure& client, int status, const JsonDocument& document) {
        const size_t length = measureJson(document);
        if (length >= localAdminJsonBodyCapacity) { sendText(client, 500, "application/json; charset=utf-8", "{\"error\":\"Внутрішня помилка\"}"); return; }
        if (headers(client, status, "application/json; charset=utf-8", length)) sendJsonBody(client, document, length);
    }

    __attribute__((noinline)) void error(BearSSL::WiFiClientSecure& client, int status, const char* message) {
        StaticJsonDocument<160> document;
        document["error"] = message;
        sendJson(client, status, document);
    }

    void sendStatic(BearSSL::WiFiClientSecure& client, const char* path, const char* mime) {
        File file = LittleFS.open(path, "r");
        if (!file) { error(client, 404, "Не знайдено"); return; }
        const size_t length = file.size();
        if (!headers(client, 200, mime, length)) { file.close(); return; }
        uint8_t chunk[256];
        const uint32_t deadline = millis() + 5000;
        while (file.available() && !expired(deadline, millis()) && !expired(transactionDeadline_, millis())) {
            const int n = file.read(chunk, sizeof(chunk));
            if (n <= 0 || !writeAll(client, chunk, size_t(n))) break;
            if (expired(transactionDeadline_, millis())) break;
            optimistic_yield(1000);
        }
        file.close();
    }

    __attribute__((noinline)) void sendSettings(BearSSL::WiFiClientSecure& client, int status) {
        StaticJsonDocument<512> document;
        SensitiveBytes wipeDocument(reinterpret_cast<char*>(&document), sizeof(document));
        JsonObject value = document.createNestedObject("settings");
        const Settings& settings = settings_.current();
        value["city"] = settings.city; value["latitude"] = settings.latitude; value["longitude"] = settings.longitude;
        value["territory"] = settings.territory; value["dayBrightness"] = settings.dayBrightness;
        value["nightBrightness"] = settings.nightBrightness; value["nightEnabled"] = settings.nightEnabled;
        value["nightStart"] = settings.nightStart; value["nightEnd"] = settings.nightEnd;
        value["rotate"] = settings.rotate; value["rotationSeconds"] = settings.rotationSeconds;
        value["face"] = uint8_t(settings.face); value["nightFace"] = uint8_t(settings.nightFace); value["rotationSet"] = settings.rotationSet; value["reduceMotion"] = settings.reduceMotion;
        value["weatherCard"] = settings.weatherCard; value["collegeCard"] = settings.collegeCard; value["minuteOfSilence"] = settings.minuteOfSilence;
        document["revision"] = settings_.revision();
        document["csrf"] = csrfToken_;
        sendJson(client, status, document);
    }

    static const char* alertName(State state) {
        switch (state) {
            case State::Clear: return "clear"; case State::Active: return "active";
            case State::Partial: return "partial"; case State::Preliminary: return "preliminary";
            default: return "unknown";
        }
    }

    __attribute__((noinline)) void sendStatus(BearSSL::WiFiClientSecure& client) {
        StaticJsonDocument<localAdminStatusDocumentCapacity> document;
        const ClockReading time = runtime_.time();
        const View alert = runtime_.alertView();
        document["device"] = "GeekMagic SmallTV Ultra";
        document["firmware"] = "Кандидат Stage 8C.37";
        const bool online = WiFi.status() == WL_CONNECTED;
        document["wifi"] = online;
        document["wifiDisconnectsObserved"] = wifi_.disconnects();
        document["wifiObservedStateSeconds"] = wifi_.stateSeconds(runtime_.monotonicNow());
        if (online) document["wifiRssiDbm"] = WiFi.RSSI();
        else document["wifiRssiDbm"] = nullptr;
        document["otaSupported"] = false;
        document["clockKnown"] = time.valid;
        document["heap"] = ESP.getFreeHeap(); document["maxBlock"] = ESP.getMaxFreeBlockSize();
        document["settingsRevision"] = settings_.revision();
        document["storageRecovered"] = storage_.recovered();
        JsonObject a = document.createNestedObject("alert");
        a["territory"] = settings_.current().territory; a["state"] = alertName(alert.state);
        a["fresh"] = alert.current; a["warning"] = alert.warning;
        a["level"] = alert.level == ThreatLevel::Red ? "red" : alert.level == ThreatLevel::Yellow ? "yellow" : "unknown";
        a["lastKnown"] = alertName(alert.lastKnown);
        a["retained"] = alert.previouslyActive && alert.state != State::Active;
        JsonObject performance=document.createNestedObject("performance");
        performance["maxDrawGapMs"]=diagnostics_.maxDrawGapMs;
        performance["maxAlertCycleMs"]=diagnostics_.maxAlertCycleMs;
        performance["maxWeatherCycleMs"]=diagnostics_.maxWeatherCycleMs;
        performance["maxAdminCycleMs"]=diagnostics_.maxAdminCycleMs;
        // Snapshot arrays are ordered: GET, body, close, total, age in milliseconds.
        addTiming(performance.createNestedArray("alerts"),diagnostics_.alerts);
        addTiming(performance.createNestedArray("weather"),diagnostics_.weather);
        if (document.overflowed()) {
            sendText(client, 500, "application/json; charset=utf-8", "{\"error\":\"Внутрішня помилка\"}");
            return;
        }
        sendJson(client, 200, document);
    }

    static void addTiming(JsonArray array,const RequestTimingSnapshot& timing){
        if(!timing.valid)return;
        array.add(timing.getMs);array.add(timing.bodyMs);array.add(timing.closeMs);
        array.add(timing.totalMs);array.add(uint32_t(millis()-timing.sampledAtMs));
    }

    using PostDocument = StaticJsonDocument<localAdminPostDocumentCapacity>;
    bool parseJson(PostDocument& document) {
        if (std::strcmp(request_.contentType, "application/json")) return false;
        const DeserializationError result = deserializeJson(document, request_.body, request_.bodyLength,
                                                            DeserializationOption::NestingLimit(4));
        return !result && document.is<JsonObjectConst>();
    }

    bool integer(JsonVariantConst value, int32_t minimum, int32_t maximum, int32_t& result) const {
        if (!value.is<int32_t>()) return false;
        const int64_t number = value.as<int64_t>();
        if (number < minimum || number > maximum) return false;
        result = int32_t(number);
        return true;
    }

    bool parseSettings(JsonObjectConst object, Settings& result) const {
        const size_t optionalPresent = !object["reduceMotion"].isNull() + !object["weatherCard"].isNull() +
                                       !object["collegeCard"].isNull() + !object["minuteOfSilence"].isNull();
        if (!localAdminSettingsShapeOk(object.size(), optionalPresent)) return false;
        JsonVariantConst city = object["city"];
        if (!city.is<const char*>()) return false;
        const JsonString cityValue = city.as<JsonString>();
        if (!cityValue || !cityValue.size() || cityValue.size() >= sizeof(result.city) ||
            std::memchr(cityValue.c_str(), 0, cityValue.size())) return false;
        std::memcpy(result.city, cityValue.c_str(), cityValue.size()); result.city[cityValue.size()] = 0;

        int32_t n = 0;
        if (!integer(object["latitude"], -90000000, 90000000, n)) return false;
        result.latitude = n;
        if (!integer(object["longitude"], -180000000, 180000000, n)) return false;
        result.longitude = n;
        if (!integer(object["territory"], 0, 65535, n)) return false;
        result.territory = uint16_t(n);
        if (!integer(object["dayBrightness"], 0, 100, n)) return false;
        result.dayBrightness = uint8_t(n);
        if (!integer(object["nightBrightness"], 0, 100, n)) return false;
        result.nightBrightness = uint8_t(n);
        if (!object["nightEnabled"].is<bool>() || !object["rotate"].is<bool>()) return false;
        result.nightEnabled = object["nightEnabled"].as<bool>(); result.rotate = object["rotate"].as<bool>();
        if (!integer(object["nightStart"], 0, 1439, n)) return false;
        result.nightStart = uint16_t(n);
        if (!integer(object["nightEnd"], 0, 1439, n)) return false;
        result.nightEnd = uint16_t(n);
        if (!integer(object["rotationSeconds"], 10, 300, n)) return false;
        result.rotationSeconds = uint16_t(n);
        if (!integer(object["face"], 0, 3, n)) return false;
        result.face = static_cast<Face>(n);
        if (!integer(object["nightFace"], 0, 4, n)) return false;
        result.nightFace = static_cast<Face>(n);
        if (!integer(object["rotationSet"], 0, 1, n)) return false;
        result.rotationSet = uint8_t(n);
        // Optional switches: an older page keeps the current choice instead of resetting it.
        const Settings& current = settings_.current();
        if (!optionalBool(object["reduceMotion"], current.reduceMotion, result.reduceMotion) ||
            !optionalBool(object["weatherCard"], current.weatherCard, result.weatherCard) ||
            !optionalBool(object["collegeCard"], current.collegeCard, result.collegeCard) ||
            !optionalBool(object["minuteOfSilence"], current.minuteOfSilence, result.minuteOfSilence)) return false;
        return validSettings(result);
    }

    static bool optionalBool(JsonVariantConst value, bool fallback, bool& out) {
        if (value.isNull()) { out = fallback; return true; }
        if (!value.is<bool>()) return false;
        out = value.as<bool>();
        return true;
    }

    void dispatch(BearSSL::WiFiClientSecure& client) {
        if (!std::strcmp(request_.method, "GET")) {
            if (!std::strcmp(request_.path, "/")) return sendStatic(client, "/www/index.html", "text/html; charset=utf-8");
            if (!std::strcmp(request_.path, "/diagnostics")) return sendFlashText(client, 200, "text/html; charset=utf-8", diagnosticsPage);
            if (!std::strcmp(request_.path, "/assets/clock.png")) return sendStatic(client, "/www/assets/clock.png", "image/png");
            if (!std::strcmp(request_.path, "/assets/college-logo.png")) return sendStatic(client, "/www/assets/college-logo.png", "image/png");
            if (!std::strcmp(request_.path, "/assets/analog.png")) return sendStatic(client, "/www/assets/analog.png", "image/png");
            if (!std::strcmp(request_.path, "/assets/modular.png")) return sendStatic(client, "/www/assets/modular.png", "image/png");
            if (!std::strcmp(request_.path, "/assets/night.png")) return sendStatic(client, "/www/assets/night.png", "image/png");
            if (!std::strcmp(request_.path, "/assets/weather-day.png")) return sendStatic(client, "/www/assets/weather-day.png", "image/png");
            if (!std::strcmp(request_.path, "/assets/alert.png")) return sendStatic(client, "/www/assets/alert.png", "image/png");
            if (!std::strcmp(request_.path, "/assets/alert-yellow.png")) return sendStatic(client, "/www/assets/alert-yellow.png", "image/png");
            if (!std::strcmp(request_.path, "/assets/alert-red.png")) return sendStatic(client, "/www/assets/alert-red.png", "image/png");
            if (!std::strcmp(request_.path, "/api/settings")) return sendSettings(client, 200);
            if (!std::strcmp(request_.path, "/api/status")) return sendStatus(client);
            return error(client, 404, "Не знайдено");
        }
        if (std::strcmp(request_.method, "POST")) return error(client, 405, "Метод не підтримується");
        return handlePost(client);
    }

    // A separate frame keeps the 1 KB request document off the stack while serving GET.
    __attribute__((noinline)) void handlePost(BearSSL::WiFiClientSecure& client) {
        if (!sameOrigin() || std::strcmp(request_.contentType, "application/json")) return error(client, 403, "Недозволене джерело запиту");

        // applyPost() releases its 1 KB document before the response needs the stack.
        const PostResult result = applyPost();
        if (result.status != 200) return error(client, result.status, result.message);
        sendSettings(client, 200);
    }

    struct PostResult { int status; const char* message; };

    __attribute__((noinline)) PostResult applyPost() {
        // The document lives in the object, not on the 4 KB stack: a save writes a file from here and the
        // board measured only 240 bytes of stack left with the page open.
        PostDocument& document = postDocument_;
        document.clear();
        SensitiveBytes wipeDocument(reinterpret_cast<char*>(&document), sizeof(document));
        if (!parseJson(document)) return {400, "Некоректний запит"};
        if (!csrf()) return {403, "Недійсний маркер запиту"};
        if (std::strcmp(request_.path, "/api/settings")) return {404, "Не знайдено"};
        return saveSettings(document);
    }

    PostResult saveSettings(JsonDocument& document) {
        JsonVariantConst revision = document["revision"];
        if (!revision.is<uint32_t>() || revision.as<uint32_t>() != settings_.revision())
            return {409, "Налаштування змінилися. Оновіть сторінку."};
        JsonObjectConst object = document["settings"].as<JsonObjectConst>();
        Settings candidate = settings_.current();
        if (!parseSettings(object, candidate)) return {400, "Перевірте параметри та територію."};
        ChangeSet changes;
        const SaveResult result = settings_.save(candidate, settings_.revision(), storage_, changes);
        if (result == SaveResult::Conflict) return {409, "Налаштування змінилися. Оновіть сторінку."};
        if (result == SaveResult::Invalid) return {400, "Перевірте параметри та територію."};
        if (result == SaveResult::StorageError) return {500, "Не вдалося зберегти налаштування."};
        if (result == SaveResult::Unchanged) return {200, nullptr};
        if (result == SaveResult::Saved && !runtime_.configure(settings_.current()))
            return {503, "Пристрій обробляє попередній запит."};
        return {200, nullptr};
    }

    PostDocument postDocument_;
    Runtime& runtime_;
    SettingsController& settings_;
    LittleFsStateStore& storage_;
    const WifiDiagnostics& wifi_;
    const RuntimeDiagnostics& diagnostics_;
    BearSSL::WiFiServerSecure server_;
    BearSSL::ServerSessions serverSessions_;
    BearSSL::X509List* chain_ = nullptr;
    BearSSL::PrivateKey* key_ = nullptr;
    Request request_{};
    char csrfToken_[33]{};
    uint32_t transactionDeadline_ = 0;
    uint32_t responseBytes_=0;
    uint16_t responseStatus_=0;
    bool responseWriteComplete_=true;
    bool active_ = false;
    StartError startError_ = StartError::None;
};
} // namespace geekdesk
#endif
