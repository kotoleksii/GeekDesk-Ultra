#include "geekdesk/HttpResponsePolicy.h"
#include <cstdlib>
#include <iostream>
using namespace geekdesk;

static unsigned checks = 0;
static void check(bool condition, const char* label) {
    if (!condition) { std::cerr << "FAIL: " << label << '\n'; std::exit(1); }
    ++checks;
    std::cout << "PASS: " << label << '\n';
}

static HttpResponsePolicy classify(int status = 200,
                                   bool hasLength = true, const char* length = "27", int parsed = 27,
                                   bool hasTransfer = false, const char* transfer = "",
                                   const char* encoding = "", bool allowChunked = false,
                                   bool allowClose = false, bool hasAge = false, const char* age = "") {
    return classifyHttpResponse(status, hasLength, length, parsed, hasTransfer, transfer,
                                encoding, allowChunked, allowClose, 4096, hasAge, age);
}

int main() {
    auto fixed = classify();
    check(fixed.bodyAccepted() && fixed.framing == HttpBodyFraming::ContentLength && fixed.contentLength == 27,
          "matching Content-Length accepted");
    check(classify(200, true, "0027", 27).bodyAccepted(), "leading-zero Content-Length accepted");
    check(!classify(200, true, "28", 27).bodyAccepted(), "declared and parsed lengths must match");
    check(!classify(200, true, "27x", 27).bodyAccepted(), "malformed Content-Length rejected");
    check(!classify(200, true, "0", 0).bodyAccepted(), "empty fixed body rejected");
    check(!classify(200, true, "4097", 4097).bodyAccepted(), "oversized body rejected");
    check(!classify(200, true, nullptr, 27).bodyAccepted(), "missing length value rejected");
    check(!classify(200, true, "27", -1).bodyAccepted(), "unknown parsed size with Content-Length rejected");

    const auto close = classify(200, false, nullptr, -1, false, "", "", false, true);
    check(close.bodyAccepted() && close.framing == HttpBodyFraming::CloseDelimited,
          "close-delimited body accepted only when enabled");
    check(!classify(200, false, nullptr, -1).bodyAccepted(), "close-delimited weather response rejected");
    check(!classify(200, false, nullptr, 27, false, "", "", false, true).bodyAccepted(),
          "inconsistent close-delimited size rejected");

    const auto chunked = classify(200, false, nullptr, -1, true, "chunked", "", true);
    check(chunked.bodyAccepted() && chunked.framing == HttpBodyFraming::Chunked,
          "single chunked response accepted when enabled");
    check(classify(200, false, nullptr, -1, true, "Chunked", "", true).bodyAccepted(),
          "chunked token comparison is case-insensitive");
    check(!classify(200, false, nullptr, -1, true, "chunked", "", false).bodyAccepted(),
          "chunked response rejected when disabled");
    check(!classify(200, true, "27", 27, true, "chunked", "", true).bodyAccepted(),
          "Transfer-Encoding and Content-Length conflict rejected");
    check(!classify(200, false, nullptr, 27, true, "chunked", "", true).bodyAccepted(),
          "chunked response with unexpected parsed length rejected");
    check(!classify(200, false, nullptr, -1, true, "gzip, chunked", "", true).bodyAccepted(),
          "stacked transfer coding rejected");
    check(!classify(200, false, nullptr, -1, true, "chunked gzip", "", true).bodyAccepted(),
          "trailing transfer coding token rejected");

    check(classify(200, true, "27", 27, false, "", "IDENTITY").bodyAccepted(),
          "identity content coding comparison is case-insensitive");
    check(!classify(200, true, "27", 27, false, "", "gzip").bodyAccepted(),
          "compressed body rejected");
    check(!classify(200, true, "27", 27, false, "", "identity gzip").bodyAccepted(),
          "trailing content coding token rejected");
    check(!classify(204).bodyAccepted(), "non-200 response rejected");
    check(!classify(403).statusAccepted, "HTTP authorization failure not accepted");

    const auto noAge = classify(200, true, "27", 27);
    check(!noAge.cacheAgeKnown && noAge.cacheAgeSeconds == 0, "absent Age remains unknown");
    const auto zeroAge = classify(200, true, "27", 27, false, "", "", false, false, true, "000");
    check(zeroAge.cacheAgeKnown && zeroAge.cacheAgeSeconds == 0, "zero Age accepted");
    const auto staleAge = classify(200, true, "27", 27, false, "", "", false, false, true, "1");
    check(staleAge.cacheAgeKnown && staleAge.cacheAgeSeconds != 0, "nonzero Age marked stale");
    const auto invalidAge = classify(200, true, "27", 27, false, "", "", false, false, true, "bad");
    check(invalidAge.cacheAgeKnown && invalidAge.cacheAgeSeconds != 0, "malformed Age fails closed as stale");

    std::cout << checks << " HTTP response policy checks passed\n";
}
