#include "scythe/schema/logical_types.h"

#include <cstdint>
#include <type_traits>

#include "gtest/gtest.h"
#include "pulse/core/stringify.h"
#include "scythe/data/physical_types.h"

namespace scythe {

namespace {

using Kind = LogicalType::Kind;

TEST(LogicalTypesTest, LogicalType) {
  EXPECT_EQ(LogicalType{}, LogicalType::Invalid());
  EXPECT_EQ(LogicalType::Boolean().kind, Kind::kBoolean);
  EXPECT_EQ(LogicalType::TinyInt().kind, Kind::kTinyInt);
  EXPECT_EQ(LogicalType::SmallInt().kind, Kind::kSmallInt);
  EXPECT_EQ(LogicalType::Integer().kind, Kind::kInteger);
  EXPECT_EQ(LogicalType::BigInt().kind, Kind::kBigInt);
  EXPECT_EQ(LogicalType::Float().kind, Kind::kFloat);
  EXPECT_EQ(LogicalType::Double().kind, Kind::kDouble);
  EXPECT_EQ(LogicalType::Varchar().kind, Kind::kVarchar);

  EXPECT_NE(LogicalType::Integer(), LogicalType::BigInt());
  EXPECT_NE(LogicalType::Integer(),
            (LogicalType{.kind = Kind::kInteger, .precision = 1}));
  EXPECT_NE(LogicalType::Integer(),
            (LogicalType{.kind = Kind::kInteger, .scale = 1}));
  EXPECT_NE(LogicalType::Integer(),
            (LogicalType{.kind = Kind::kInteger, .flags = 1}));

  static_assert(sizeof(LogicalType) == 4);
  static_assert(std::is_trivially_copyable_v<LogicalType>);
}

TEST(LogicalTypesTest, Dispatch) {
  for (uint8_t i = 1; i < static_cast<uint8_t>(Kind::kLogicalTypeSize); ++i) {
    const auto k = static_cast<Kind>(i);
    EXPECT_EQ(DispatchLogicalType(k, [](auto s) { return decltype(s)::kId; }),
              k);
  }
}

TEST(LogicalTypesTest, ToPhysicalType) {
  EXPECT_EQ(ToPhysicalType(Kind::kBoolean), PhysicalType::kBool);
  EXPECT_EQ(ToPhysicalType(Kind::kTinyInt), PhysicalType::kInt8);
  EXPECT_EQ(ToPhysicalType(Kind::kSmallInt), PhysicalType::kInt16);
  EXPECT_EQ(ToPhysicalType(Kind::kInteger), PhysicalType::kInt32);
  EXPECT_EQ(ToPhysicalType(Kind::kBigInt), PhysicalType::kInt64);
  EXPECT_EQ(ToPhysicalType(Kind::kFloat), PhysicalType::kFloat32);
  EXPECT_EQ(ToPhysicalType(Kind::kDouble), PhysicalType::kFloat64);
  EXPECT_EQ(ToPhysicalType(Kind::kVarchar), PhysicalType::kVarchar);
  EXPECT_EQ(ToPhysicalType(Kind::kInvalid), PhysicalType::kInvalid);
  EXPECT_EQ(ToPhysicalType(Kind::kLogicalTypeSize), PhysicalType::kInvalid);
  static_assert(ToPhysicalType(Kind::kInteger) == PhysicalType::kInt32);
}

TEST(LogicalTypesTest, Stringify) {
  EXPECT_EQ(pulse::ToString(Kind::kBoolean), "BOOLEAN");
  EXPECT_EQ(pulse::ToString(Kind::kTinyInt), "TINYINT");
  EXPECT_EQ(pulse::ToString(Kind::kSmallInt), "SMALLINT");
  EXPECT_EQ(pulse::ToString(Kind::kInteger), "INTEGER");
  EXPECT_EQ(pulse::ToString(Kind::kBigInt), "BIGINT");
  EXPECT_EQ(pulse::ToString(Kind::kFloat), "FLOAT");
  EXPECT_EQ(pulse::ToString(Kind::kDouble), "DOUBLE");
  EXPECT_EQ(pulse::ToString(Kind::kVarchar), "VARCHAR");
  EXPECT_EQ(pulse::ToString(Kind::kInvalid), "UNKNOWN");
  EXPECT_EQ(pulse::ToString(Kind::kLogicalTypeSize), "UNKNOWN");
  EXPECT_EQ(
      pulse::ToString(LogicalType::Integer()),
      "scythe::LogicalType{.kind=INTEGER,.precision=0,.scale=0,.flags=0}");
}

}  // namespace

}  // namespace scythe
