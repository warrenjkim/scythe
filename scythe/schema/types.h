#pragma once

#include <cstdint>
#include <string>

#include "pulse/core/stringify.h"
#include "pulse/strings/cat.h"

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

inline constexpr PhysicalType ToPhysicalType(LogicalType::Kind kind) {
  switch (kind) {
    case LogicalType::Kind::kInvalid:
    case LogicalType::Kind::kLogicalTypeSize:
      return PhysicalType::kInvalid;
    case LogicalType::Kind::kBoolean:
      return PhysicalType::kBool;
    case LogicalType::Kind::kTinyInt:
      return PhysicalType::kInt8;
    case LogicalType::Kind::kSmallInt:
      return PhysicalType::kInt16;
    case LogicalType::Kind::kInteger:
      return PhysicalType::kInt32;
    case LogicalType::Kind::kBigInt:
      return PhysicalType::kInt64;
    case LogicalType::Kind::kFloat:
      return PhysicalType::kFloat32;
    case LogicalType::Kind::kDouble:
      return PhysicalType::kFloat64;
    case LogicalType::Kind::kVarchar:
      return PhysicalType::kVarchar;
  }
}

}  // namespace scythe

template <>
struct pulse::Stringify<scythe::LogicalType::Kind> {
  static std::string ToString(const scythe::LogicalType::Kind& kind) {
    switch (kind) {
      case scythe::LogicalType::Kind::kBoolean:
        return "BOOLEAN";
      case scythe::LogicalType::Kind::kTinyInt:
        return "TINYINT";
      case scythe::LogicalType::Kind::kSmallInt:
        return "SMALLINT";
      case scythe::LogicalType::Kind::kInteger:
        return "INTEGER";
      case scythe::LogicalType::Kind::kBigInt:
        return "BIGINT";
      case scythe::LogicalType::Kind::kFloat:
        return "FLOAT";
      case scythe::LogicalType::Kind::kDouble:
        return "DOUBLE";
      case scythe::LogicalType::Kind::kVarchar:
        return "VARCHAR";
      case scythe::LogicalType::Kind::kInvalid:
      case scythe::LogicalType::Kind::kLogicalTypeSize:
        return "UNKNOWN";
    }
    return "UNKNOWN";
  }
};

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

template <>
struct pulse::Stringify<scythe::LogicalType> {
  static std::string ToString(const scythe::LogicalType& type) {
    return pulse::strings::Cat(
        "LogicalType{.kind=", type.kind, ",.precision=", type.precision,
        ",.scale=", type.scale, ",.flags=", type.flags, "}");
  }
};
