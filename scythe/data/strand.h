#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>

#include "pulse/core/stringify.h"
#include "pulse/strings/cat.h"

namespace scythe {

namespace internal {

struct LargeStrand {
  uint32_t size;
  char prefix[4];
  const char* ptr;
};

struct SmallStrand {
  uint32_t size;
  char data[sizeof(LargeStrand) - sizeof(LargeStrand::size)];
};

}  // namespace internal

// TODO(maybe move to pulse)
class Strand {
 public:
  static constexpr uint32_t kInlineCapacity =
      sizeof(internal::SmallStrand::data);

  Strand() = default;

  // Builds a view over `bytes` with size `size`. Short strings are stored in
  // the view directly. Longer strings are referenced, so the caller is
  // responsible for keeping the underlying string alive.
  explicit Strand(const char* bytes, size_t size) : sso{} {
    if (size <= kInlineCapacity) {
      sso.size = static_cast<uint32_t>(size);
      std::memcpy(sso.data, bytes, size);
    } else {
      str.size = static_cast<uint32_t>(size);
      std::memcpy(str.prefix, bytes, sizeof(str.prefix));
      str.ptr = bytes;
    }
  }

  // NOTE: We can read `size` through either.
  constexpr uint32_t Size() const { return sso.size; }

  constexpr bool Inlined() const { return Size() <= kInlineCapacity; }

  // NOTE: Always assume the returned pointer is only valid if the underlying
  // data does not move.
  constexpr const char* Data() const { return Inlined() ? sso.data : str.ptr; }

  constexpr std::string_view string_view() const { return {Data(), Size()}; }

  friend bool operator==(const Strand& lhs, const Strand& rhs) {
    if (Key(lhs) != Key(rhs)) {
      return false;
    }

    if (lhs.Inlined()) {
      return InlineTail(lhs) == InlineTail(rhs);
    }

    return std::memcmp(lhs.str.ptr, rhs.str.ptr, lhs.str.size) == 0;
  }

  friend bool operator!=(const Strand& lhs, const Strand& rhs) {
    return !(lhs == rhs);
  }

 private:
  // Returns the size and prefix as a uint64_t.
  static uint64_t Key(const Strand& v) {
    uint64_t key;
    std::memcpy(&key, &v, sizeof(key));

    return key;
  }

  // Returns the tail of `sso`, including its zero fill.
  static uint64_t InlineTail(const Strand& v) {
    uint64_t tail;
    std::memcpy(&tail, v.sso.data + sizeof(internal::SmallStrand::size),
                sizeof(tail));

    return tail;
  }

  union {
    internal::SmallStrand sso;
    internal::LargeStrand str;
  };
};

}  // namespace scythe

template <>
struct pulse::Stringify<scythe::Strand> {
  static std::string ToString(const scythe::Strand& s) {
    return pulse::strings::Cat(
        "Strand{\"", s.string_view(), "\", size=", s.Size(),
        ", inline=", s.Inlined() ? "true" : "false", "}");
  }
};
