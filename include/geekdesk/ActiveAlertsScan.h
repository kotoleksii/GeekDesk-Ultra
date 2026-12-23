#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
namespace geekdesk {
// Streaming scan of the Alerts.in.ua `/v1/alerts/active.json` body (about 32 KB for the whole country).
// It holds one alert object at a time, so it fits the board's heap, and answers a single question:
// does an active alert of one oblast carry the guided aerial bomb threat?
// It changes no alert level and has no say in clearing an alert.
// The object owns a 1.5 KB buffer: keep it in static storage, never on the 4 KB task stack.
class ActiveAlertsScan {
public:
    enum class Outcome : uint8_t { Incomplete, Complete, Malformed };
    explicit ActiveAlertsScan(uint16_t oblastUid) : oblast_(oblastUid) {}
    void feed(const char* data, size_t size) {
        for (size_t i = 0; i < size && outcome_ == Outcome::Incomplete; ++i) byte(data[i]);
    }
    // Call after the last chunk: a body that stops inside the array or an object is not a result.
    void finish() {
        if (outcome_ == Outcome::Incomplete) outcome_ = arrayClosed_ && depth_ == 0 ? Outcome::Complete : Outcome::Malformed;
    }
    Outcome outcome() const { return outcome_; }
    // Meaningful only when the outcome is Complete.
    bool guidedBombs() const { return outcome_ == Outcome::Complete && found_; }
private:
    static constexpr size_t capacity = 1536;
    static constexpr int alertsDepth = 2, alertDepth = 3;
    static bool isDigit(char c) { return c >= '0' && c <= '9'; }
    static bool isSpace(char c) { return c == ' ' || c == '\n' || c == '\r' || c == '\t'; }
    bool insideAlert() const { return inArray_ && depth_ >= alertDepth; }
    void byte(char c) {
        if (inString_) { stringByte(c); return; }
        if (isSpace(c)) return;
        if (c == '"') inString_ = true;
        else if (c == '{' || c == '[') { open(c); return; }
        else if (c == '}' || c == ']') { close(c); return; }
        store(c);
    }
    void stringByte(char c) {
        if (!escaped_ && c == '"') inString_ = false;
        escaped_ = !escaped_ && c == '\\';
        store(c);
    }
    void open(char c) {
        if (c == '[' && depth_ == 1 && !sawArray_) { sawArray_ = inArray_ = true; depth_ = alertsDepth; return; }
        ++depth_;
        if (inArray_ && depth_ == alertDepth) length_ = 0;
        store(c);
    }
    void close(char c) {
        if (depth_ == 0) { outcome_ = Outcome::Malformed; return; }
        store(c);
        --depth_;
        if (inArray_ && depth_ == alertsDepth && c == '}') endAlert();
        else if (inArray_ && depth_ == 1 && c == ']') { inArray_ = false; arrayClosed_ = true; }
    }
    void store(char c) {
        if (!insideAlert()) return;
        if (length_ >= capacity - 1) { outcome_ = Outcome::Malformed; return; }
        text_[length_++] = c;
    }
    void endAlert() {
        text_[length_] = 0;
        if (inOblast() && std::strstr(text_, "\"threat_type\":\"guided_aerial_bombs\"")) found_ = true;
    }
    bool inOblast() const {
        static const char key[] = "\"location_oblast_uid\":";
        const char* p = std::strstr(text_, key);
        if (!p) return false;
        p += sizeof(key) - 1;
        uint32_t value = 0; bool any = false;
        for (; isDigit(*p); ++p) { value = value * 10 + uint32_t(*p - '0'); any = true; if (value > 65535) return false; }
        return any && value == oblast_;
    }
    uint16_t oblast_; Outcome outcome_ = Outcome::Incomplete;
    int depth_ = 0; bool inString_ = false, escaped_ = false, inArray_ = false, sawArray_ = false, arrayClosed_ = false, found_ = false;
    size_t length_ = 0; char text_[capacity];
};
} // namespace geekdesk
