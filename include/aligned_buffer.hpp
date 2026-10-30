#pragma once
// Small RAII helper that hands out 64-byte aligned float storage.
// Stand-in for MmapArena (Task 1.1) in tests and benchmarks.
#include <cstddef>
#include <new>
#include <utility>

namespace vdb {

class AlignedBuffer {
public:
    static constexpr std::size_t kAlignment = 64;  // cache line (also satisfies 32)

    explicit AlignedBuffer(std::size_t count)
        : size_(count),
          data_(static_cast<float*>(::operator new(count * sizeof(float),
                                                   std::align_val_t{kAlignment}))) {}

    ~AlignedBuffer() { release(); }

    AlignedBuffer(const AlignedBuffer&) = delete;
    AlignedBuffer& operator=(const AlignedBuffer&) = delete;

    AlignedBuffer(AlignedBuffer&& o) noexcept
        : size_(std::exchange(o.size_, 0)), data_(std::exchange(o.data_, nullptr)) {}

    AlignedBuffer& operator=(AlignedBuffer&& o) noexcept {
        if (this != &o) {
            release();
            size_ = std::exchange(o.size_, 0);
            data_ = std::exchange(o.data_, nullptr);
        }
        return *this;
    }

    float* data() noexcept { return data_; }
    const float* data() const noexcept { return data_; }
    std::size_t size() const noexcept { return size_; }
    float& operator[](std::size_t i) noexcept { return data_[i]; }
    const float& operator[](std::size_t i) const noexcept { return data_[i]; }

private:
    void release() noexcept {
        if (data_) ::operator delete(data_, std::align_val_t{kAlignment});
        data_ = nullptr;
    }
    std::size_t size_;
    float* data_;
};

}  // namespace vdb
