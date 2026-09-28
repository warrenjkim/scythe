#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <type_traits>
#include <utility>

#include "pulse/core/stringify.h"
#include "pulse/core/type_list.h"
#include "scythe/data/strand.h"

namespace scythe {

enum class PhysicalType : uint8_t {
  kInvalid = 0,
  kBool,
  kInt8,
  kInt16,
  kInt32,
  kInt64,
  kFloat32,
  kFloat64,
  kVarchar,
  kPhysicalTypeSize,
};

namespace physical {

template <PhysicalType P, typename T, bool kFixed = true>
struct Tag {
  using CppType = T;

  static constexpr PhysicalType kId = P;
  static constexpr bool kFixedWidth = kFixed;
  static constexpr size_t kByteWidth = sizeof(T);
};

struct Bool : Tag<PhysicalType::kBool, uint8_t> {};
struct Int8 : Tag<PhysicalType::kInt8, int8_t> {};
struct Int16 : Tag<PhysicalType::kInt16, int16_t> {};
struct Int32 : Tag<PhysicalType::kInt32, int32_t> {};
struct Int64 : Tag<PhysicalType::kInt64, int64_t> {};
struct Float32 : Tag<PhysicalType::kFloat32, float> {};
struct Float64 : Tag<PhysicalType::kFloat64, double> {};
struct Varchar : Tag<PhysicalType::kVarchar, Strand, false> {};

using All =
    pulse::TypeList<Bool, Int8, Int16, Int32, Int64, Float32, Float64, Varchar>;

}  // namespace physical

template <typename T>
concept PhysicalTag = std::is_same_v<decltype(T::kId), const PhysicalType>;

// Invokes `f` with the `physical::` tag for `type`, which must be valid.
template <typename F>
constexpr decltype(auto) DispatchPhysicalType(PhysicalType type, F&& f) {
  switch (type) {
    case PhysicalType::kBool:
      return std::forward<F>(f)(physical::Bool{});
    case PhysicalType::kInt8:
      return std::forward<F>(f)(physical::Int8{});
    case PhysicalType::kInt16:
      return std::forward<F>(f)(physical::Int16{});
    case PhysicalType::kInt32:
      return std::forward<F>(f)(physical::Int32{});
    case PhysicalType::kInt64:
      return std::forward<F>(f)(physical::Int64{});
    case PhysicalType::kFloat32:
      return std::forward<F>(f)(physical::Float32{});
    case PhysicalType::kFloat64:
      return std::forward<F>(f)(physical::Float64{});
    case PhysicalType::kVarchar:
      return std::forward<F>(f)(physical::Varchar{});
    case PhysicalType::kInvalid:
    case PhysicalType::kPhysicalTypeSize:
      break;
  }

  std::unreachable();
}

constexpr size_t ByteWidthOf(PhysicalType type) {
  return DispatchPhysicalType(
      type, [](auto tag) { return decltype(tag)::kByteWidth; });
}

}  // namespace scythe

template <>
struct pulse::Stringify<scythe::PhysicalType> {
  static std::string ToString(const scythe::PhysicalType& type) {
    switch (type) {
      case scythe::PhysicalType::kBool:
        return "scythe::PhysicalType::kBool";
      case scythe::PhysicalType::kInt8:
        return "scythe::PhysicalType::kInt8";
      case scythe::PhysicalType::kInt16:
        return "scythe::PhysicalType::kInt16";
      case scythe::PhysicalType::kInt32:
        return "scythe::PhysicalType::kInt32";
      case scythe::PhysicalType::kInt64:
        return "scythe::PhysicalType::kInt64";
      case scythe::PhysicalType::kFloat32:
        return "scythe::PhysicalType::kFloat32";
      case scythe::PhysicalType::kFloat64:
        return "scythe::PhysicalType::kFloat64";
      case scythe::PhysicalType::kVarchar:
        return "scythe::PhysicalType::kVarchar";
      case scythe::PhysicalType::kInvalid:
        return "scythe::PhysicalType::kInvalid";
      case scythe::PhysicalType::kPhysicalTypeSize:
        return "scythe::PhysicalType::kPhysicalTypeSize";
    }
  }
};
