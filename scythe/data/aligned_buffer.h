#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>

#include "pulse/core/stringify.h"
#include "pulse/strings/cat.h"

namespace scythe {

// An owned, cacheline-aligned block of type-erased bytes.
class AlignedBuffer {
 public:
  // The width of an AVX-512 register.
  static constexpr size_t kAlignment = 64;

  explicit AlignedBuffer(size_t size)
      : data_(static_cast<uint8_t*>(
            std::aligned_alloc(kAlignment, RoundUpToAlignment(size)))),
        size_(size) {}

  ~AlignedBuffer() { std::free(data_); }

  AlignedBuffer(const AlignedBuffer&) = delete;
  AlignedBuffer& operator=(const AlignedBuffer&) = delete;

  AlignedBuffer(AlignedBuffer&& other) noexcept
      : data_(std::exchange(other.data_, nullptr)),
        size_(std::exchange(other.size_, 0)) {}

  AlignedBuffer& operator=(AlignedBuffer&& other) noexcept {
    if (this != &other) {
      std::free(data_);
      data_ = std::exchange(other.data_, nullptr);
      size_ = std::exchange(other.size_, 0);
    }
    return *this;
  }

  uint8_t* data() { return data_; }

  const uint8_t* data() const { return data_; }

  size_t size() const { return size_; }

 private:
  static constexpr size_t RoundUpToAlignment(size_t size) {
    return (size + kAlignment - 1) & ~(kAlignment - 1);
  }

  uint8_t* data_;
  size_t size_;
};

}  // namespace scythe

template <>
struct pulse::Stringify<scythe::AlignedBuffer> {
  static std::string ToString(const scythe::AlignedBuffer& b) {
    // TODO(Stringify overload for const void*)
    auto addr = [](const void* p) {
      char buf[2 + sizeof(void*) * 2 + 1];
      std::snprintf(buf, sizeof(buf), "%p", p);
      return std::string(buf);
    };

    return pulse::strings::Cat("AlignedBuffer{size=", b.size(),
                               ", data=", addr(b.data()), "}");
  }
};
