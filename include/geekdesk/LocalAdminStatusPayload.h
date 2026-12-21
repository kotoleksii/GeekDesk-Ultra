#pragma once
#include <cstddef>

namespace geekdesk {
// Keep the worst-case status snapshot and serialized response off the overflow path.
constexpr size_t localAdminStatusDocumentCapacity = 1408;
constexpr size_t localAdminJsonBodyCapacity = 768;
constexpr size_t localAdminHeaderCapacity = 512;
} // namespace geekdesk
