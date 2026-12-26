#include "geekdesk/LocalAdminStatusPayload.h"
#include <ArduinoJson.h>
#include <cassert>
#include <cstdint>
#include <cstdio>

template <typename Document>
static void fillMaximumStatus(Document& document) {
    document["device"] = "GeekMagic SmallTV Ultra";
    document["firmware"] = "Кандидат Stage 8C.37";
    document["wifi"] = true;
    document["wifiDisconnectsObserved"] = UINT32_MAX;
    document["wifiObservedStateSeconds"] = UINT32_MAX;
    document["wifiRssiDbm"] = -127;
    document["otaSupported"] = false;
    document["clockKnown"] = true;
    document["heap"] = UINT32_MAX;
    document["maxBlock"] = UINT32_MAX;
    document["settingsRevision"] = UINT32_MAX;
    document["storageRecovered"] = true;
    JsonObject alert = document.createNestedObject("alert");
    alert["territory"] = UINT16_MAX;
    alert["state"] = "preliminary";
    alert["fresh"] = true;
    alert["warning"] = true;
    alert["level"] = "unknown";
    alert["lastKnown"] = "preliminary";
    alert["retained"] = true;
    JsonObject performance = document.createNestedObject("performance");
    performance["maxDrawGapMs"] = UINT32_MAX;
    performance["maxAlertCycleMs"] = UINT32_MAX;
    performance["maxWeatherCycleMs"] = UINT32_MAX;
    performance["maxAdminCycleMs"] = UINT32_MAX;
    JsonArray alerts = performance.createNestedArray("alerts");
    JsonArray weather = performance.createNestedArray("weather");
    for (uint8_t i = 0; i < 5; ++i) {
        alerts.add(UINT32_MAX);
        weather.add(UINT32_MAX);
    }

}

int main() {
    StaticJsonDocument<1024> oldCapacity;
    fillMaximumStatus(oldCapacity);
    assert(oldCapacity.overflowed());

    StaticJsonDocument<geekdesk::localAdminStatusDocumentCapacity> document;
    fillMaximumStatus(document);
    assert(!document.overflowed());
    char body[geekdesk::localAdminJsonBodyCapacity];
    const size_t required = measureJson(document);
    assert(required < sizeof(body));
    assert(serializeJson(document, body, sizeof(body)) == required);

    char headers[geekdesk::localAdminHeaderCapacity];
    const int headerBytes = std::snprintf(headers, sizeof(headers),
        "HTTP/1.1 %d %s\r\nContent-Type: %s\r\nContent-Length: %lu\r\nConnection: close\r\n"
        "Cache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\nX-Frame-Options: DENY\r\n"
        "Referrer-Policy: no-referrer\r\nContent-Security-Policy: default-src 'self'; style-src 'self' 'unsafe-inline'; "
        "script-src 'self' 'unsafe-inline'; img-src 'self'; connect-src 'self'; form-action 'self'; "
        "frame-ancestors 'none'; base-uri 'none'\r\n\r\n",
        500, "Internal Server Error", "application/json; charset=utf-8", static_cast<unsigned long>(required));
    assert(headerBytes > 0 && static_cast<size_t>(headerBytes) < sizeof(headers));
    // What the page posts (14 required + 4 optional switches) is accepted; older and malformed shapes behave as designed.
    assert(geekdesk::localAdminSettingsShapeOk(18, 4));
    assert(geekdesk::localAdminSettingsShapeOk(14, 0));
    assert(geekdesk::localAdminSettingsShapeOk(16, 2));
    assert(!geekdesk::localAdminSettingsShapeOk(15, 0));
    assert(!geekdesk::localAdminSettingsShapeOk(19, 4));
    assert(!geekdesk::localAdminSettingsShapeOk(13, 0));
}
