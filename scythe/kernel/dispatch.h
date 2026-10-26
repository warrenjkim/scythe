#pragma once

#include <utility>

#include "scythe/data/physical_types.h"
#include "scythe/data/vector.h"

namespace scythe {

// Invokes `k` with `v`'s kernel args.
template <typename Kernel>
decltype(auto) Dispatch(const Vector& v, Kernel&& k) {
  return DispatchPhysicalType(
      v.physical_type(), [&](auto tag) -> decltype(auto) {
        return std::forward<Kernel>(k)(v.Args<decltype(tag)>());
      });
}

}  // namespace scythe
