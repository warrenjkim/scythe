#pragma once

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "pulse/core/stringify.h"
#include "pulse/strings/cat.h"

namespace scythe {

class BitSet {
 public:
  static constexpr size_t kBitsPerWord = 8 * sizeof(uint64_t);

  explicit BitSet(size_t size)
      : size_(size), bits_((size + kBitsPerWord - 1) / kBitsPerWord) {}

  bool Get(size_t i) const { return bits_[Word(i)] & (uint64_t{1} << Bit(i)); }

  void Set(size_t i) { bits_[Word(i)] |= (uint64_t{1} << Bit(i)); }

  void Unset(size_t i) { bits_[Word(i)] &= ~(uint64_t{1} << Bit(i)); }

  void SetAll() {
    std::fill(bits_.begin(), bits_.end(), UINT64_MAX);

    if (size_ % kBitsPerWord != 0) {
      bits_.back() = (uint64_t{1} << (size_ % kBitsPerWord)) - 1;
    }
  }

  void ClearAll() { std::fill(bits_.begin(), bits_.end(), uint64_t{0}); }

  void And(const BitSet& other) {
    for (size_t i = 0; i < bits_.size(); ++i) {
      bits_[i] &= other.bits_[i];
    }
  }

  void Or(const BitSet& other) {
    for (size_t i = 0; i < bits_.size(); ++i) {
      bits_[i] |= other.bits_[i];
    }
  }

  void Not() {
    for (uint64_t& word : bits_) {
      word = ~word;
    }

    if (size_ % kBitsPerWord != 0) {
      bits_.back() &= (uint64_t{1} << (size_ % kBitsPerWord)) - 1;
    }
  }

  void Truncate(size_t size) {
    size_ = size;
    bits_.resize((size + kBitsPerWord - 1) / kBitsPerWord);
    if (size % kBitsPerWord != 0) {
      bits_.back() &= (uint64_t{1} << (size % kBitsPerWord)) - 1;
    }
  }

  size_t Count() const {
    size_t count = 0;
    for (uint64_t word : bits_) {
      count += static_cast<size_t>(std::popcount(word));
    }

    return count;
  }

  size_t size() const { return size_; }

 private:
  friend struct pulse::Stringify<BitSet>;

  static constexpr size_t Word(size_t i) { return i / kBitsPerWord; }

  static constexpr size_t Bit(size_t i) { return i % kBitsPerWord; }

  size_t size_;
  std::vector<uint64_t> bits_;
};

}  // namespace scythe

template <>
struct pulse::Stringify<scythe::BitSet> {
  static std::string ToString(const scythe::BitSet& b) {
    std::string result =
        pulse::strings::Cat("scythe::BitSet{.size_=", b.size_, ",.bits_=");
    result.reserve(result.size() + b.size_);

    for (size_t i = 0; i < b.size_; i++) {
      pulse::strings::Append(&result, size_t{b.Get(i)});
    }

    return pulse::strings::Cat(result, "}");
  }
};
