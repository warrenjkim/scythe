#pragma once

#include <span>

#include "scythe/data/physical_types.h"
#include "scythe/data/validity_mask.h"

namespace scythe {

// The typed view of a `Vector` that a kernel receives.
//
// TODO(other encodings produce the same args via an index mapping)
template <PhysicalTag P>
struct KernelArgs {
  std::span<const typename P::CppType> values;
  const ValidityMask& mask;
};

}  // namespace scythe
