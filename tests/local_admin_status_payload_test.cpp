#include "geekdesk/LocalAdminStatusPayload.h"
#include "geekdesk/LocalAdminSettings.h"
#include "geekdesk/SensitiveBytes.h"
#include <ArduinoJson.h>
#include <cassert>
#include <cstdint>
#include <cstdio>

struct TestSettingsStore : geekdesk::SettingsStore {
    bool accept = false;
    unsigned calls = 0;
    bool commit(const geekdesk::Settings&, uint32_t) override { ++calls; return accept; }
};

template <typename Document>
static void fillMaximumStatus(Document& document) {
    document["device"] = "GeekMagic SmallTV Ultra";
    document["firmware"] = geekdesk::localAdminFirmwareLabel;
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

    // A wiped document must remain usable for the next POST, including after invalid JSON.
    StaticJsonDocument<geekdesk::localAdminPostDocumentCapacity> post;
    for (unsigned attempt = 0; attempt < 4; ++attempt) {
        assert(post.capacity() >= geekdesk::localAdminPostDocumentCapacity);
        {
            geekdesk::ResetSensitiveObject<decltype(post)> reset(post);
            char valid[] = R"({"revision":1,"settings":{"city":"Test","latitude":1,"longitude":2,"territory":12,"dayBrightness":80,"nightBrightness":10,"nightEnabled":true,"rotate":false,"nightStart":1320,"nightEnd":420,"rotationSeconds":30,"face":0,"nightFace":4,"rotationSet":0,"reduceMotion":false,"weatherCard":true,"collegeCard":false,"minuteOfSilence":true}})";
            char invalid[] = "{";
            geekdesk::SensitiveBytes wipeValid(valid, sizeof(valid));
            geekdesk::SensitiveBytes wipeInvalid(invalid, sizeof(invalid));
            const auto result = attempt == 1 ? deserializeJson(post, invalid) : deserializeJson(post, valid);
            if (attempt == 1) assert(result);
            else {
                assert(!result && !post.overflowed());
                const JsonObjectConst settings = post["settings"].as<JsonObjectConst>();
                assert(geekdesk::localAdminSettingsShapeOk(settings.size(), 4));
                assert(settings["city"] == "Test");
                geekdesk::SettingsController controller;
                geekdesk::Settings candidate = controller.current();
                assert(geekdesk::local_admin_settings::parse(settings, controller.current(), candidate));
                assert(candidate.territory == 12 && candidate.latitude == 1 && candidate.longitude == 2);
                assert(candidate.weatherCard && !candidate.collegeCard && candidate.minuteOfSilence);
                TestSettingsStore store;
                geekdesk::ChangeSet changes;
                assert(controller.save(candidate, 1, store, changes) == geekdesk::SaveResult::StorageError);
                assert(controller.revision() == 1 && store.calls == 1);
                store.accept = true;
                assert(controller.save(candidate, 1, store, changes) == geekdesk::SaveResult::Saved);
                assert(controller.revision() == 2 && store.calls == 2);
                assert(controller.save(candidate, 2, store, changes) == geekdesk::SaveResult::Unchanged);
                assert(store.calls == 2);
                JsonObject editable = post["settings"].as<JsonObject>();
                editable["dayBrightness"] = 101;
                assert(!geekdesk::local_admin_settings::parse(editable, controller.current(), candidate));
                editable["dayBrightness"] = 80;
                editable["reduceMotion"] = nullptr;
                assert(!geekdesk::local_admin_settings::parse(editable, controller.current(), candidate));
                editable.remove("reduceMotion");
                candidate = controller.current();
                assert(geekdesk::local_admin_settings::parse(editable, controller.current(), candidate));
                assert(candidate.reduceMotion == controller.current().reduceMotion);
            }
        }
        assert(post.isNull() && !post.overflowed());
    }
    std::puts("LocalAdmin JSON, repeated reset and settings save checks passed");
}
