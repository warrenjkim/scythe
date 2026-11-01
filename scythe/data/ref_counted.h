#pragma once

#include <memory>
#include <string>
#include <utility>

#include "pulse/core/pretty_function.h"
#include "pulse/core/stringify.h"
#include "pulse/strings/cat.h"

namespace scythe {

// TODO(implement an intrusive ref counter).
template <typename T>
using RefCounted = std::shared_ptr<T>;

template <typename T, typename... Args>
RefCounted<T> MakeRefCounted(Args&&... args) {
  return std::make_shared<T>(std::forward<Args>(args)...);
}

}  // namespace scythe

template <typename T>
struct pulse::Stringify<scythe::RefCounted<T>> {
  static std::string ToString(const scythe::RefCounted<T>& p) {
    return p == nullptr ? "nullptr"
                        : pulse::strings::Cat(
                              "scythe::RefCounted<", pulse::TypeName<T>(),
                              ">{.ptr=", static_cast<const void*>(p.get()),
                              ",.count=", p.use_count(), "}");
  }
};
