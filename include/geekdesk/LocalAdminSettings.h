#pragma once
#include "SettingsCore.h"
#include "LocalAdminStatusPayload.h"
#include <ArduinoJson.h>

namespace geekdesk {
namespace local_admin_settings {
inline bool optionalBool(JsonVariantConst value, bool fallback, bool& out) {
    if (value.isNull()) { out = fallback; return true; }
    if (!value.is<bool>()) return false;
    out = value.as<bool>();
    return true;
}

inline bool integer(JsonVariantConst value, int32_t minimum, int32_t maximum, int32_t& result) {
    if (!value.is<int32_t>()) return false;
    const int64_t number = value.as<int64_t>();
    if (number < minimum || number > maximum) return false;
    result = int32_t(number);
    return true;
}

inline bool parse(JsonObjectConst object, const Settings& current, Settings& result) {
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
    if (!optionalBool(object["reduceMotion"], current.reduceMotion, result.reduceMotion) ||
        !optionalBool(object["weatherCard"], current.weatherCard, result.weatherCard) ||
        !optionalBool(object["collegeCard"], current.collegeCard, result.collegeCard) ||
        !optionalBool(object["minuteOfSilence"], current.minuteOfSilence, result.minuteOfSilence)) return false;
    return validSettings(result);
}

} // namespace local_admin_settings
} // namespace geekdesk
