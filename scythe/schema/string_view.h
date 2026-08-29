#pragma once

#include <cstdint>

namespace scythe {

// TODO(maybe move to pulse)
struct StringView {
  uint32_t size;
  char prefix[4];
  union {
    char sso[8];
    const char* ptr;
  };

  static constexpr uint32_t kInlineCapacity = sizeof(prefix) + sizeof(sso);

  constexpr bool Inlined() const { return size <= kInlineCapacity; }
};

}  // namespace scythe
