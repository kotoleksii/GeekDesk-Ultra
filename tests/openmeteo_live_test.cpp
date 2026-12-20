#include "geekdesk/OpenMeteoDecode.h"
#include <json-c/json.h>
#include <cstdint>
#include <cstring>
#include <iostream>

using namespace geekdesk;

struct Node {
    json_object* value;
    Node get(const char* key) const {
        json_object* result = nullptr;
        return {value && json_object_object_get_ex(value, key, &result) ? result : nullptr};
    }
    Node at(unsigned index) const {
        return {value && json_object_is_type(value, json_type_array) ? json_object_array_get_idx(value, index) : nullptr};
    }
    unsigned size() const {
        return value && json_object_is_type(value, json_type_array) ? json_object_array_length(value) : 0;
    }
    bool number(double& result) const {
        if (!value || (!json_object_is_type(value, json_type_double) && !json_object_is_type(value, json_type_int))) return false;
        result = json_object_get_double(value);
        return true;
    }
    bool textEquals(const char* expected) const {
        return value && json_object_is_type(value, json_type_string) && std::strcmp(json_object_get_string(value), expected) == 0;
    }
    bool isNull() const { return !value || json_object_is_type(value, json_type_null); }
};

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: live_openmeteo_test RESPONSE.json\n";
        return 2;
    }
    json_object* document = json_object_from_file(argv[1]);
    if (!document) {
        std::cerr << "FAIL: live Open-Meteo response is not valid JSON\n";
        return 1;
    }

    const Node root{document};
    double nowValue = 0;
    if (!root.get("current").get("time").number(nowValue) || nowValue < 0) {
        json_object_put(document);
        std::cerr << "FAIL: response has no valid current.time\n";
        return 1;
    }
    const uint64_t now = static_cast<uint64_t>(nowValue);
    WeatherSample sample;
    const bool decoded = decodeOpenMeteo(root, now, sample);
    json_object_put(document);
    if (!decoded) {
        std::cerr << "FAIL: firmware weather decoder rejected the live response\n";
        return 1;
    }

    uint8_t localHour = 0;
    if (!localWeatherHour(sample.hours[0].utc, sample.utcOffset, localHour)) {
        std::cerr << "FAIL: decoder returned an unusable forecast timezone offset\n";
        return 1;
    }
    std::cout << "PASS: live Open-Meteo JSON decoded by the firmware weather decoder\n"
              << "PASS: offset=" << sample.utcOffset << " seconds; future hours=" << unsigned(sample.count)
              << "; first local forecast hour=" << unsigned(localHour) << "\n";
    return 0;
}
