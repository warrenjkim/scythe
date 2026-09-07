#pragma once

#include <span>

#include "scythe/data/type_traits.h"
#include "scythe/data/validity_mask.h"
#include "scythe/schema/types.h"

// TODO(add more storage encodings)

namespace scythe {

namespace internal {

template <PhysicalType P>
struct FlatStorageArgs {
  std::span<const typename PhysicalTypeTraits<P>::CppType> values;
  const ValidityMask& mask;
};

}  // namespace internal

}  // namespace scythe
