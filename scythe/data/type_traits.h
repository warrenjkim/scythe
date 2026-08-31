#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>

#include "pulse/core/stringify.h"
#include "scythe/data/strand.h"
#include "scythe/schema/types.h"

namespace scythe {

template <PhysicalType P>
struct PhysicalTypeTraits;

template <>
struct PhysicalTypeTraits<PhysicalType::kBool> {
  using CppType = uint8_t;
  static constexpr std::string_view kCppTypeName = "uint8_t";
  static constexpr bool kFixedWidth = true;
  static constexpr size_t kByteWidth = sizeof(CppType);
};

template <>
struct PhysicalTypeTraits<PhysicalType::kInt8> {
  using CppType = int8_t;
  static constexpr std::string_view kCppTypeName = "int8_t";
  static constexpr bool kFixedWidth = true;
  static constexpr size_t kByteWidth = sizeof(CppType);
};

template <>
struct PhysicalTypeTraits<PhysicalType::kInt16> {
  using CppType = int16_t;
  static constexpr std::string_view kCppTypeName = "int16_t";
  static constexpr bool kFixedWidth = true;
  static constexpr size_t kByteWidth = sizeof(CppType);
};

template <>
struct PhysicalTypeTraits<PhysicalType::kInt32> {
  using CppType = int32_t;
  static constexpr std::string_view kCppTypeName = "int32_t";
  static constexpr bool kFixedWidth = true;
  static constexpr size_t kByteWidth = sizeof(CppType);
};

template <>
struct PhysicalTypeTraits<PhysicalType::kInt64> {
  using CppType = int64_t;
  static constexpr std::string_view kCppTypeName = "int64_t";
  static constexpr bool kFixedWidth = true;
  static constexpr size_t kByteWidth = sizeof(CppType);
};

template <>
struct PhysicalTypeTraits<PhysicalType::kFloat32> {
  using CppType = float;
  static constexpr std::string_view kCppTypeName = "float";
  static constexpr bool kFixedWidth = true;
  static constexpr size_t kByteWidth = sizeof(CppType);
};

template <>
struct PhysicalTypeTraits<PhysicalType::kFloat64> {
  using CppType = double;
  static constexpr std::string_view kCppTypeName = "double";
  static constexpr bool kFixedWidth = true;
  static constexpr size_t kByteWidth = sizeof(CppType);
};

template <>
struct PhysicalTypeTraits<PhysicalType::kVarchar> {
  using CppType = Strand;
  static constexpr std::string_view kCppTypeName = "scythe::Strand";
  static constexpr bool kFixedWidth = false;
  static constexpr size_t kByteWidth = sizeof(CppType);
};

// Invokes `f` with a `PhysicalTypeTraits<P>` tag for the given runtime type.
// All arms must yield the same type.
template <typename F>
constexpr decltype(auto) DispatchPhysicalType(PhysicalType type, F&& f) {
  switch (type) {
    case PhysicalType::kBool:
      return std::forward<F>(f)(PhysicalTypeTraits<PhysicalType::kBool>{});
    case PhysicalType::kInt8:
      return std::forward<F>(f)(PhysicalTypeTraits<PhysicalType::kInt8>{});
    case PhysicalType::kInt16:
      return std::forward<F>(f)(PhysicalTypeTraits<PhysicalType::kInt16>{});
    case PhysicalType::kInt32:
      return std::forward<F>(f)(PhysicalTypeTraits<PhysicalType::kInt32>{});
    case PhysicalType::kInt64:
      return std::forward<F>(f)(PhysicalTypeTraits<PhysicalType::kInt64>{});
    case PhysicalType::kFloat32:
      return std::forward<F>(f)(PhysicalTypeTraits<PhysicalType::kFloat32>{});
    case PhysicalType::kFloat64:
      return std::forward<F>(f)(PhysicalTypeTraits<PhysicalType::kFloat64>{});
    case PhysicalType::kVarchar:
      return std::forward<F>(f)(PhysicalTypeTraits<PhysicalType::kVarchar>{});
    case PhysicalType::kInvalid:
    case PhysicalType::kPhysicalTypeSize:
      break;
  }

  std::unreachable();
}

// Returns the byte width of the physical type.
constexpr size_t ByteWidthOf(PhysicalType type) {
  return DispatchPhysicalType(
      type, [](auto traits) { return decltype(traits)::kByteWidth; });
}

}  // namespace scythe

template <scythe::PhysicalType P>
struct pulse::Stringify<scythe::PhysicalTypeTraits<P>> {
  static std::string ToString(const scythe::PhysicalTypeTraits<P>&) {
    return pulse::strings::Cat(
        "PhysicalTypeTraits<", P,
        ">{.CppType=", scythe::PhysicalTypeTraits<P>::kCppTypeName,
        ",.kFixedWidth=", scythe::PhysicalTypeTraits<P>::kFixedWidth,
        ",.kByteWidth=", scythe::PhysicalTypeTraits<P>::kByteWidth, "}");
  }
};
