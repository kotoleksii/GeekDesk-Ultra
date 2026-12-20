#include "geekdesk/AlertsInUa.h"
#include <iostream>
#include <string>

int main() {
    std::string body;
    char chunk[256];
    while (std::cin.read(chunk, sizeof(chunk)) || std::cin.gcount()) {
        body.append(chunk, static_cast<size_t>(std::cin.gcount()));
        if (body.size() > geekdesk::AlertsInUaDecoder::maxBody) return 2;
    }
    geekdesk::ThreatLevel level = geekdesk::ThreatLevel::Unknown;
    const auto status = geekdesk::AlertsInUaDecoder::decode(
        body.data(), body.size(), geekdesk::alertsInUaZaporizhzhiaUid, &level);
    if (status == geekdesk::Observation::Unknown) {
        std::cerr << "FAIL: Alerts.in.ua response did not contain a valid UID 12 status\n";
        return 1;
    }
    const char* observation = status == geekdesk::Observation::Clear ? "clear" :
        status == geekdesk::Observation::Active ? "active" :
        status == geekdesk::Observation::Partial ? "partial" : "preliminary";
    const char* threat = level == geekdesk::ThreatLevel::Red ? "red" :
        level == geekdesk::ThreatLevel::Yellow ? "yellow" : "unknown";
    std::cout << "UID 12: " << observation << ", threat level " << threat << '\n';
    return 0;
}
