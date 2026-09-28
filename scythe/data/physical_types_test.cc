#include "scythe/data/physical_types.h"

#include <cstdint>
#include <type_traits>

#include "gtest/gtest.h"
#include "pulse/core/stringify.h"
#include "scythe/data/strand.h"

namespace scythe {

namespace {

TEST(PhysicalTypesTest, Tags) {
  static_assert(std::is_same_v<physical::Bool::CppType, uint8_t>);
  static_assert(std::is_same_v<physical::Int8::CppType, int8_t>);
  static_assert(std::is_same_v<physical::Int16::CppType, int16_t>);
  static_assert(std::is_same_v<physical::Int32::CppType, int32_t>);
  static_assert(std::is_same_v<physical::Int64::CppType, int64_t>);
  static_assert(std::is_same_v<physical::Float32::CppType, float>);
  static_assert(std::is_same_v<physical::Float64::CppType, double>);
  static_assert(std::is_same_v<physical::Varchar::CppType, Strand>);
  static_assert(PhysicalTag<physical::Int32>);
  static_assert(!PhysicalTag<int>);
}

TEST(PhysicalTypesTest, Dispatch) {
  for (uint8_t i = 1; i < static_cast<uint8_t>(PhysicalType::kPhysicalTypeSize);
       ++i) {
    const auto t = static_cast<PhysicalType>(i);
    EXPECT_EQ(DispatchPhysicalType(t, [](auto s) { return decltype(s)::kId; }),
              t);
    EXPECT_EQ(DispatchPhysicalType(
                  t, [](auto s) { return decltype(s)::kFixedWidth; }),
              t != PhysicalType::kVarchar);
  }

  int v = 0;
  DispatchPhysicalType(PhysicalType::kInt8, [&](auto) -> int& { return v; }) =
      1;
  EXPECT_EQ(v, 1);
}

TEST(PhysicalTypesTest, ByteWidthOf) {
  EXPECT_EQ(ByteWidthOf(PhysicalType::kBool), 1u);
  EXPECT_EQ(ByteWidthOf(PhysicalType::kInt8), 1u);
  EXPECT_EQ(ByteWidthOf(PhysicalType::kInt16), 2u);
  EXPECT_EQ(ByteWidthOf(PhysicalType::kInt32), 4u);
  EXPECT_EQ(ByteWidthOf(PhysicalType::kInt64), 8u);
  EXPECT_EQ(ByteWidthOf(PhysicalType::kFloat32), 4u);
  EXPECT_EQ(ByteWidthOf(PhysicalType::kFloat64), 8u);
  EXPECT_EQ(ByteWidthOf(PhysicalType::kVarchar), sizeof(Strand));
  static_assert(ByteWidthOf(PhysicalType::kInt32) == 4);
}

TEST(PhysicalTypesTest, Stringify) {
  EXPECT_EQ(pulse::ToString(PhysicalType::kInt32),
            "scythe::PhysicalType::kInt32");
  EXPECT_EQ(pulse::ToString(PhysicalType::kVarchar),
            "scythe::PhysicalType::kVarchar");
  EXPECT_EQ(pulse::ToString(PhysicalType::kInvalid),
            "scythe::PhysicalType::kInvalid");
  EXPECT_EQ(pulse::ToString(PhysicalType::kPhysicalTypeSize),
            "scythe::PhysicalType::kPhysicalTypeSize");
}

}  // namespace

}  // namespace scythe
