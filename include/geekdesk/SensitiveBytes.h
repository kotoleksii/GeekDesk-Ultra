#pragma once
#include <cstddef>
#include <cstdint>
#include <new>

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

// Restore the object after wiping it: objects such as StaticJsonDocument contain
// internal pointers and cannot safely be reused after a raw memory wipe.
template <typename T>
class ResetSensitiveObject final {
public:
    explicit ResetSensitiveObject(T& object) noexcept : object_(object) {}
    ~ResetSensitiveObject() {
        object_.~T();
        { SensitiveBytes wipe(&object_, sizeof(object_)); }
        ::new (static_cast<void*>(&object_)) T();
    }
    ResetSensitiveObject(const ResetSensitiveObject&) = delete;
    ResetSensitiveObject& operator=(const ResetSensitiveObject&) = delete;
private:
    T& object_;
};
} // namespace geekdesk
