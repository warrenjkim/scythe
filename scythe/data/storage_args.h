#pragma once

#include <span>

#include "scythe/data/physical_types.h"
#include "scythe/data/validity_mask.h"

// TODO(add more storage encodings)

namespace scythe {

namespace internal {

template <PhysicalTag P>
struct FlatStorageArgs {
  std::span<const typename P::CppType> values;
  const ValidityMask& mask;
};

}  // namespace internal

}  // namespace scythe
