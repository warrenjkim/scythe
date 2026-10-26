#pragma once

#include <cstddef>
#include <string>

#include "pulse/core/stringify.h"
#include "pulse/strings/cat.h"
#include "scythe/data/bit_set.h"

namespace scythe {

class ValidityMask {
 public:
  explicit ValidityMask(size_t size) : bits_(size) { bits_.SetAll(); }

  size_t size() const { return bits_.size(); }

  bool IsValid(size_t row) const { return bits_.Get(row); }

  bool IsNull(size_t row) const { return !bits_.Get(row); }

  void SetValid(size_t row) { bits_.Set(row); }

  void SetNull(size_t row) { bits_.Unset(row); }

  bool AllValid() const { return bits_.Count() == bits_.size(); }

  bool AllNull() const { return bits_.Count() == 0; }

  void SetAllValid() { bits_.SetAll(); }

  void SetAllNull() { bits_.ClearAll(); }

  size_t CountValid() const { return bits_.Count(); }

  void Truncate(size_t size) { bits_.Truncate(size); }

  void And(const ValidityMask& other) { bits_.And(other.bits_); }

 private:
  friend struct pulse::Stringify<ValidityMask>;

  BitSet bits_;
};

}  // namespace scythe

template <>
struct pulse::Stringify<scythe::ValidityMask> {
  static std::string ToString(const scythe::ValidityMask& m) {
    return pulse::strings::Cat("scythe::ValidityMask{.validity_=", m.bits_,
                               "}");
  }
};
