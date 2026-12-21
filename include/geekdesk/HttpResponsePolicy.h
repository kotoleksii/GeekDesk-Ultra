#pragma once
#include <cstddef>
#include <cstdint>

namespace geekdesk {

enum class HttpBodyFraming : uint8_t { Invalid, ContentLength, CloseDelimited, Chunked };

struct HttpResponsePolicy {
    HttpBodyFraming framing = HttpBodyFraming::Invalid;
    uint32_t contentLength = 0;
    uint32_t cacheAgeSeconds = 0;
    bool statusAccepted = false;
    bool identityEncoding = false;
    bool cacheAgeKnown = false;

    bool bodyAccepted() const {
        return statusAccepted && identityEncoding && framing != HttpBodyFraming::Invalid;
    }
};

inline const char* trimHttpWhitespace(const char* value) {
    if (!value) return "";
    while (*value == ' ' || *value == '\t') ++value;
    return value;
}

inline bool httpValueEqualsIgnoreCase(const char* value, const char* expected) {
    value = trimHttpWhitespace(value);
    if (!expected) return false;
    size_t length = 0;
    while (value[length]) ++length;
    while (length && (value[length - 1] == ' ' || value[length - 1] == '\t')) --length;
    size_t expectedLength = 0;
    while (expected[expectedLength]) ++expectedLength;
    if (length != expectedLength) return false;
    for (size_t i = 0; i < length; ++i) {
        unsigned char a = static_cast<unsigned char>(value[i]);
        unsigned char b = static_cast<unsigned char>(expected[i]);
        if (a >= 'A' && a <= 'Z') a = static_cast<unsigned char>(a + ('a' - 'A'));
        if (b >= 'A' && b <= 'Z') b = static_cast<unsigned char>(b + ('a' - 'A'));
        if (a != b) return false;
    }
    return true;
}

inline bool parseBoundedContentLength(const char* value, uint32_t maximum, uint32_t& parsed) {
    if (!value || !*value) return false;
    uint32_t result = 0;
    for (const char* p = value; *p; ++p) {
        const unsigned char c = static_cast<unsigned char>(*p);
        if (c < '0' || c > '9') return false;
        const uint32_t digit = uint32_t(c - '0');
        if (digit > maximum || result > (maximum - digit) / 10U) return false;
        result = result * 10U + digit;
    }
    if (!result) return false;
    parsed = result;
    return true;
}

inline HttpResponsePolicy classifyHttpResponse(
    int status,
    bool hasContentLength, const char* contentLength, int parsedLength,
    bool hasTransferEncoding, const char* transferEncoding,
    const char* contentEncoding,
    bool allowChunked, bool allowCloseDelimited, uint32_t maximumBody,
    bool hasAge, const char* age) {
    HttpResponsePolicy result;
    result.statusAccepted = status == 200;
    result.identityEncoding = !contentEncoding || !*contentEncoding ||
                              httpValueEqualsIgnoreCase(contentEncoding, "identity");

    if (hasAge && age && *age) {
        result.cacheAgeKnown = true;
        for (const char* p = age; *p; ++p) {
            if (*p < '0' || *p > '9' || *p != '0') {
                result.cacheAgeSeconds = 1;
                break;
            }
        }
    }

    if (hasTransferEncoding) {
        if (!hasContentLength && parsedLength == -1 && allowChunked &&
            httpValueEqualsIgnoreCase(transferEncoding, "chunked")) {
            result.framing = HttpBodyFraming::Chunked;
        }
        return result;
    }

    if (hasContentLength) {
        uint32_t declared = 0;
        if (parseBoundedContentLength(contentLength, maximumBody, declared) &&
            parsedLength > 0 && declared == static_cast<uint32_t>(parsedLength)) {
            result.framing = HttpBodyFraming::ContentLength;
            result.contentLength = declared;
        }
        return result;
    }

    if (parsedLength == -1 && allowCloseDelimited) result.framing = HttpBodyFraming::CloseDelimited;
    return result;
}

} // namespace geekdesk
