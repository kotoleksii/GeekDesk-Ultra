#pragma once
#include <cstddef>
#include <cstdint>

namespace geekdesk {
class SensitiveBytes final {
public:
    SensitiveBytes(void* buffer, size_t size) noexcept
        : bytes_(static_cast<volatile uint8_t*>(buffer)), size_(size) {}
    ~SensitiveBytes() { clear(); }

    SensitiveBytes(const SensitiveBytes&) = delete;
    SensitiveBytes& operator=(const SensitiveBytes&) = delete;

    void clear() noexcept {
        while (size_) bytes_[--size_] = 0;
    }

private:
    volatile uint8_t* bytes_;
    size_t size_;
};
} // namespace geekdesk
