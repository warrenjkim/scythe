#pragma once

#include <cstddef>
#include <string>
#include <utility>

#include "pulse/core/stringify.h"
#include "pulse/strings/cat.h"
#include "scythe/data/aligned_buffer.h"
#include "scythe/data/arena.h"
#include "scythe/data/buffer_view.h"
#include "scythe/data/kernel_args.h"
#include "scythe/data/physical_types.h"
#include "scythe/data/ref_counted.h"
#include "scythe/data/validity_mask.h"
#include "scythe/schema/logical_types.h"

namespace scythe {

// A typed sequence of nullable values from one column.
class Vector {
 public:
  static constexpr size_t kCapacity = 2048;

  Vector(LogicalType type, RefCounted<AlignedBuffer> values, ValidityMask mask,
         RefCounted<Arena> arena = nullptr)
      : type_(type),
        size_(mask.size()),
        buffer_(std::move(values)),
        mask_(std::move(mask)),
        arena_(std::move(arena)) {}

  Vector(const Vector&) = delete;
  Vector& operator=(const Vector&) = delete;

  Vector(Vector&&) = default;
  Vector& operator=(Vector&&) = default;

  LogicalType type() const { return type_; }

  PhysicalType physical_type() const { return ToPhysicalType(type_.kind); }

  size_t size() const { return size_; }

  bool IsValid(size_t row) const { return mask_.IsValid(row); }

  template <PhysicalTag P>
  typename P::CppType GetValue(size_t row) const {
    return Values<P>().data[row];
  }

  template <PhysicalTag P>
  KernelArgs<P> Args() const {
    BufferView<P> view = Values<P>();
    return {.values = {view.data, view.count}, .mask = mask_};
  }

 private:
  friend struct pulse::Stringify<Vector>;

  template <PhysicalTag P>
  BufferView<P> Values() const {
    return BufferView<P>(*buffer_, size_);
  }

  LogicalType type_;
  size_t size_;
  RefCounted<AlignedBuffer> buffer_;
  ValidityMask mask_;
  RefCounted<Arena> arena_;
};

}  // namespace scythe

template <>
struct pulse::Stringify<scythe::Vector> {
  static std::string ToString(const scythe::Vector& v) {
    std::string values =
        scythe::DispatchPhysicalType(v.physical_type(), [&v](auto tag) {
          scythe::BufferView view = v.Values<decltype(tag)>();
          std::string out;
          for (size_t i = 0; i < view.count; ++i) {
            pulse::strings::Append(&out, i > 0 ? "," : "", view.data[i]);
          }

          return out;
        });

    return pulse::strings::Cat("scythe::Vector{.type_=", v.type_,
                               ",.size_=", v.size_, ",.values={", values,
                               "},.buffer_=", v.buffer_, ",.mask_=", v.mask_,
                               ",.arena_=", v.arena_, "}");
  }
};
