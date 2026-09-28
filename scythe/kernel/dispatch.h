#pragma once

#include <utility>

#include "scythe/data/physical_types.h"
#include "scythe/data/vector.h"

namespace scythe {

template <PhysicalTag P, typename Kernel>
decltype(auto) Dispatch(const Vector<P>& v, Kernel&& k) {
  return std::forward<Kernel>(k)(v.FlatArgs());
}

}  // namespace scythe
