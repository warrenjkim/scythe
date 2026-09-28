#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>

#include "pulse/core/stringify.h"
#include "pulse/strings/cat.h"
#include "scythe/data/physical_types.h"

namespace scythe {

struct LogicalType {
  enum class Kind : uint8_t {
    kInvalid = 0,
    kBoolean,
    kTinyInt,
    kSmallInt,
    kInteger,
    kBigInt,
    kFloat,
    kDouble,
    kVarchar,
    kLogicalTypeSize,
  };

  Kind kind{Kind::kInvalid};
  uint8_t precision{0};
  uint8_t scale{0};
  uint8_t flags{0};

  static constexpr LogicalType Invalid() {
    return LogicalType{.kind = Kind::kInvalid};
  }

  static constexpr LogicalType Boolean() {
    return LogicalType{.kind = Kind::kBoolean};
  }

  static constexpr LogicalType TinyInt() {
    return LogicalType{.kind = Kind::kTinyInt};
  }

  static constexpr LogicalType SmallInt() {
    return LogicalType{.kind = Kind::kSmallInt};
  }

  static constexpr LogicalType Integer() {
    return LogicalType{.kind = Kind::kInteger};
  }

  static constexpr LogicalType BigInt() {
    return LogicalType{.kind = Kind::kBigInt};
  }

  static constexpr LogicalType Float() {
    return LogicalType{.kind = Kind::kFloat};
  }

  static constexpr LogicalType Double() {
    return LogicalType{.kind = Kind::kDouble};
  }

  static constexpr LogicalType Varchar() {
    return LogicalType{.kind = Kind::kVarchar};
  }

  friend bool operator==(LogicalType, LogicalType) = default;
};

namespace logical {

using Kind = LogicalType::Kind;

template <Kind K, PhysicalTag P>
struct Tag {
  static constexpr Kind kId = K;
  using Physical = P;
};

struct Boolean : Tag<Kind::kBoolean, physical::Bool> {
  static constexpr std::string_view kName = "BOOLEAN";
};

struct TinyInt : Tag<Kind::kTinyInt, physical::Int8> {
  static constexpr std::string_view kName = "TINYINT";
};

struct SmallInt : Tag<Kind::kSmallInt, physical::Int16> {
  static constexpr std::string_view kName = "SMALLINT";
};

struct Integer : Tag<Kind::kInteger, physical::Int32> {
  static constexpr std::string_view kName = "INTEGER";
};

struct BigInt : Tag<Kind::kBigInt, physical::Int64> {
  static constexpr std::string_view kName = "BIGINT";
};

struct Float : Tag<Kind::kFloat, physical::Float32> {
  static constexpr std::string_view kName = "FLOAT";
};

struct Double : Tag<Kind::kDouble, physical::Float64> {
  static constexpr std::string_view kName = "DOUBLE";
};

struct Varchar : Tag<Kind::kVarchar, physical::Varchar> {
  static constexpr std::string_view kName = "VARCHAR";
};

}  // namespace logical

constexpr bool IsValid(LogicalType::Kind kind) {
  return kind != LogicalType::Kind::kInvalid &&
         kind != LogicalType::Kind::kLogicalTypeSize;
}

// Invokes `f` with the `logical::` tag for `kind`, which must be valid.
template <typename F>
constexpr decltype(auto) DispatchLogicalType(LogicalType::Kind kind, F&& f) {
  switch (kind) {
    case LogicalType::Kind::kBoolean:
      return std::forward<F>(f)(logical::Boolean{});
    case LogicalType::Kind::kTinyInt:
      return std::forward<F>(f)(logical::TinyInt{});
    case LogicalType::Kind::kSmallInt:
      return std::forward<F>(f)(logical::SmallInt{});
    case LogicalType::Kind::kInteger:
      return std::forward<F>(f)(logical::Integer{});
    case LogicalType::Kind::kBigInt:
      return std::forward<F>(f)(logical::BigInt{});
    case LogicalType::Kind::kFloat:
      return std::forward<F>(f)(logical::Float{});
    case LogicalType::Kind::kDouble:
      return std::forward<F>(f)(logical::Double{});
    case LogicalType::Kind::kVarchar:
      return std::forward<F>(f)(logical::Varchar{});
    case LogicalType::Kind::kInvalid:
    case LogicalType::Kind::kLogicalTypeSize:
      break;
  }
  std::unreachable();
}

constexpr PhysicalType ToPhysicalType(LogicalType::Kind kind) {
  if (!IsValid(kind)) {
    return PhysicalType::kInvalid;
  }
  return DispatchLogicalType(
      kind, [](auto tag) { return decltype(tag)::Physical::kId; });
}

}  // namespace scythe

template <>
struct pulse::Stringify<scythe::LogicalType::Kind> {
  static std::string ToString(const scythe::LogicalType::Kind& kind) {
    if (!scythe::IsValid(kind)) {
      return "UNKNOWN";
    }
    return std::string(scythe::DispatchLogicalType(
        kind, [](auto tag) { return decltype(tag)::kName; }));
  }
};

template <>
struct pulse::Stringify<scythe::LogicalType> {
  static std::string ToString(const scythe::LogicalType& type) {
    return pulse::strings::Cat(
        "LogicalType{.kind=", type.kind, ",.precision=", type.precision,
        ",.scale=", type.scale, ",.flags=", type.flags, "}");
  }
};
