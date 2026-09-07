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
  explicit Strand(const char* bytes, size_t size) : sso_{} {
    if (size <= kInlineCapacity) {
      sso_.size = static_cast<uint32_t>(size);
      std::memcpy(sso_.data, bytes, size);
    } else {
      str_.size = static_cast<uint32_t>(size);
      std::memcpy(str_.prefix, bytes, sizeof(str_.prefix));
      str_.ptr = bytes;
    }
  }

  // NOTE: We can read `size` through either.
  constexpr uint32_t size() const { return sso_.size; }

  constexpr bool Inlined() const { return size() <= kInlineCapacity; }

  // NOTE: Always assume the returned pointer is only valid if the underlying
  // data does not move.
  constexpr const char* Data() const {
    return Inlined() ? sso_.data : str_.ptr;
  }

  constexpr std::string_view string_view() const { return {Data(), size()}; }

  friend bool operator==(const Strand& lhs, const Strand& rhs) {
    if (Key(lhs) != Key(rhs)) {
      return false;
    }

    if (lhs.Inlined()) {
      return InlineTail(lhs) == InlineTail(rhs);
    }

    return std::memcmp(lhs.str_.ptr, rhs.str_.ptr, lhs.str_.size) == 0;
  }

  friend bool operator!=(const Strand& lhs, const Strand& rhs) {
    return !(lhs == rhs);
  }

 private:
  friend struct pulse::Stringify<Strand>;

  // Returns the size and prefix as a uint64_t.
  static uint64_t Key(const Strand& v) {
    uint64_t key;
    std::memcpy(&key, &v, sizeof(key));

    return key;
  }

  // Returns the tail of `sso_`, including its zero fill.
  static uint64_t InlineTail(const Strand& v) {
    uint64_t tail;
    std::memcpy(&tail, v.sso_.data + sizeof(internal::SmallStrand::size),
                sizeof(tail));

    return tail;
  }

  union {
    internal::SmallStrand sso_;
    internal::LargeStrand str_;
  };
};

}  // namespace scythe

template <>
struct pulse::Stringify<scythe::internal::SmallStrand> {
  static std::string ToString(const scythe::internal::SmallStrand& s) {
    return pulse::strings::Cat("scythe::internal::SmallStrand{.size=", s.size,
                               ",.data=\"", std::string_view(s.data, s.size),
                               "\"}");
  }
};

template <>
struct pulse::Stringify<scythe::internal::LargeStrand> {
  static std::string ToString(const scythe::internal::LargeStrand& s) {
    return pulse::strings::Cat("scythe::internal::LargeStrand{.size=", s.size,
                               ",.prefix=\"",
                               std::string_view(s.prefix, sizeof(s.prefix)),
                               "\",.ptr=\"", s.ptr, "\"}");
  }
};

template <>
struct pulse::Stringify<scythe::Strand> {
  static std::string ToString(const scythe::Strand& s) {
    return s.Inlined()
               ? pulse::strings::Cat("scythe::Strand{.sso_=", s.sso_, "}")
               : pulse::strings::Cat("scythe::Strand{.str_=", s.str_, "}");
  }
};
