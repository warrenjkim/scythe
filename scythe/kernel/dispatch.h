#pragma once

#include <utility>

#include "scythe/data/vector.h"
#include "scythe/schema/types.h"

namespace scythe {

template <PhysicalType P, typename Kernel>
decltype(auto) Dispatch(const Vector<P>& v, Kernel&& k) {
  return std::forward<Kernel>(k)(v.FlatArgs());
}

}  // namespace scythe
