#include "LoaderPolicy.h"
#include <cassert>
#include <iostream>
using namespace geekdesk_loader;
int main() {
    unsigned n = 0;
#define CHECK(x) do { assert(x); ++n; } while (false)
    CHECK(!validApKey(nullptr));
    CHECK(!validApKey(""));
    CHECK(!validApKey("0123456789abcdef"));
    CHECK(validApKey("0123456789abcdef0123456789abcdef"));
    CHECK(!validApKey("0123456789abcdef0123456789abcdeF"));
    CHECK(!validApKey("0123456789abcdef0123456789abcdef0"));
    Facts f{kFlashBytes, kFlashBytes, kLoaderBudget, kAppBudget, 20000};
    CHECK(flashSizeMatches(f)); CHECK(loaderWithinBudget(f));
    CHECK(appCapacityReported(f, kAppBudget)); CHECK(!installationAllowed(f));
    CHECK(!appCapacityReported(f, 0)); CHECK(!appCapacityReported(f, kAppBudget + 1));
    f.freeSketchBytes--; CHECK(!appCapacityReported(f, kAppBudget));
    f.freeSketchBytes = kAppBudget; f.physicalFlash = 0;
    CHECK(!flashSizeMatches(f)); CHECK(!appCapacityReported(f, 1)); CHECK(!installationAllowed(f));
    f.physicalFlash = kFlashBytes; f.configuredFlash = 2u * 1024u * 1024u;
    CHECK(!flashSizeMatches(f)); CHECK(!appCapacityReported(f, 1));
    f.configuredFlash = kFlashBytes; f.sketchBytes = kLoaderBudget + 1;
    CHECK(!loaderWithinBudget(f)); CHECK(!appCapacityReported(f, 1));
    f.sketchBytes = 0; CHECK(!loaderWithinBudget(f)); CHECK(!installationAllowed(f));
    std::cout << n << " loader policy checks passed\n";
}
