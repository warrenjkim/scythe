#pragma once

#include <cstddef>
#include <string>

#include "pulse/core/stringify.h"
#include "pulse/strings/cat.h"
#include "scythe/data/aligned_buffer.h"
#include "scythe/data/type_traits.h"
#include "scythe/schema/types.h"

namespace scythe {

// A non-owning, typed view over an AlignedBuffer.
//
// NOTE: The caller must keep the underlying buffer alive.
template <PhysicalType P>
struct BufferView {
  using ValueType = typename PhysicalTypeTraits<P>::CppType;

  // buffer.size() must be at least count * sizeof(ValueType).
  explicit BufferView(AlignedBuffer& buffer, size_t count)
      : data(reinterpret_cast<ValueType*>(buffer.data())), count(count) {}

  ValueType* data;
  size_t count;
};

}  // namespace scythe

template <scythe::PhysicalType P>
struct pulse::Stringify<scythe::BufferView<P>> {
  static std::string ToString(const scythe::BufferView<P>& v) {
    std::string out = pulse::strings::Cat("scythe::BufferView<", P, ">{.data={");
    for (size_t i = 0; i < v.count; i++) {
      pulse::strings::Append(&out, i > 0 ? "," : "", v.data[i]);
    }

    return pulse::strings::Cat(out, "},.count=", v.count, "}");
  }
};
