#pragma once

#include <memory>
#include <utility>

namespace scythe {

// TODO(implement an intrusive ref counter).
template <typename T>
using RefCounted = std::shared_ptr<T>;

template <typename T, typename... Args>
RefCounted<T> MakeRefCounted(Args&&... args) {
  return std::make_shared<T>(std::forward<Args>(args)...);
}

}  // namespace scythe
