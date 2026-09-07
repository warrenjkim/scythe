#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>

#include "pulse/core/stringify.h"
#include "pulse/strings/cat.h"
#include "scythe/data/aligned_buffer.h"
#include "scythe/data/ref_counted.h"

namespace scythe {

// An ordered list of indices associated with a base `Vector`.
class SelectionVector {
 public:
  explicit SelectionVector(size_t capacity)
      : indices_(MakeRefCounted<AlignedBuffer>(sizeof(uint32_t) * capacity)),
        capacity_(capacity),
        count_(0) {}

  size_t count() const { return count_; }

  std::span<const uint32_t> indices() const {
    return {reinterpret_cast<const uint32_t*>(indices_->data()), count_};
  }

  // TODO(use a BufferView when we support UInt32)
  uint32_t* data() { return reinterpret_cast<uint32_t*>(indices_->data()); }

  void set_count(size_t n) { count_ = n; }

 private:
  friend struct pulse::Stringify<SelectionVector>;

  RefCounted<AlignedBuffer> indices_;
  size_t capacity_;
  size_t count_;
};

}  // namespace scythe

template <>
struct pulse::Stringify<scythe::SelectionVector> {
  static std::string ToString(const scythe::SelectionVector& s) {
    return pulse::strings::Cat("scythe::SelectionVector{.indices_=", s.indices_,
                               ",.capacity_=", s.capacity_,
                               ",.count_=", s.count_, "}");
  }
};
