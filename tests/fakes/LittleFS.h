#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

class FakeLittleFS;

class File {
public:
    File() = default;
    explicit operator bool() const { return owner_ && open_; }
    size_t size() const;
    size_t read(uint8_t* output, size_t length);
    size_t write(const uint8_t* input, size_t length);
    void flush() {}
    void close() { open_ = false; }

private:
    friend class FakeLittleFS;
    File(FakeLittleFS* owner, std::string path, bool writable);

    FakeLittleFS* owner_ = nullptr;
    std::string path_;
    size_t position_ = 0;
    bool writable_ = false;
    bool open_ = false;
};

class FakeLittleFS {
public:
    bool exists(const char* path) const { return files_.find(path) != files_.end(); }

    File open(const char* path, const char* mode) {
        if (mode[0] == 'r') {
            if (!exists(path)) return File();
            return File(this, path, false);
        }
        if (mode[0] == 'w') {
            files_[path].clear();
            return File(this, path, true);
        }
        return File();
    }

    void clear() { files_.clear(); writeLimit_ = static_cast<size_t>(-1); failRead_ = false; }
    void limitNextWrite(size_t length) { writeLimit_ = length; }
    void failNextRead() { failRead_ = true; }
    void corrupt(const char* path, size_t offset) {
        auto it = files_.find(path);
        if (it != files_.end() && offset < it->second.size()) it->second[offset] ^= 0x80;
    }

private:
    friend class File;
    std::map<std::string, std::vector<uint8_t>> files_;
    size_t writeLimit_ = static_cast<size_t>(-1);
    bool failRead_ = false;
};

inline File::File(FakeLittleFS* owner, std::string path, bool writable)
    : owner_(owner), path_(path), writable_(writable), open_(true) {}

inline size_t File::size() const {
    if (!owner_) return 0;
    const auto it = owner_->files_.find(path_);
    return it == owner_->files_.end() ? 0 : it->second.size();
}

inline size_t File::read(uint8_t* output, size_t length) {
    if (!owner_ || !open_ || writable_) return 0;
    if (owner_->failRead_) { owner_->failRead_ = false; return 0; }
    auto it = owner_->files_.find(path_);
    if (it == owner_->files_.end() || position_ >= it->second.size()) return 0;
    const size_t count = std::min(length, it->second.size() - position_);
    std::copy_n(it->second.data() + position_, count, output);
    position_ += count;
    return count;
}

inline size_t File::write(const uint8_t* input, size_t length) {
    if (!owner_ || !open_ || !writable_) return 0;
    const size_t count = std::min(length, owner_->writeLimit_);
    owner_->writeLimit_ = static_cast<size_t>(-1);
    auto& bytes = owner_->files_[path_];
    bytes.insert(bytes.end(), input, input + count);
    return count;
}

extern FakeLittleFS LittleFS;
