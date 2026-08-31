#include "scythe/data/type_traits.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <type_traits>

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "pulse/core/stringify.h"
#include "pulse/strings/cat.h"
#include "scythe/data/strand.h"
#include "scythe/schema/types.h"

namespace scythe {

namespace {

using testing::Eq;
using ::testing::TestParamInfo;
using ::testing::TestWithParam;
using ::testing::ValuesIn;

TEST(LogicalTypeTest, DefaultConstructionIsInvalid) {
  EXPECT_EQ(LogicalType{}.kind, LogicalType::Kind::kInvalid);
  EXPECT_EQ(LogicalType{}, LogicalType::Invalid());
}

TEST(LogicalTypeTest, EqualityComparesEveryField) {
  EXPECT_EQ(LogicalType::Integer(), LogicalType::Integer());
  EXPECT_NE(LogicalType::Integer(), LogicalType::BigInt());
  EXPECT_NE(LogicalType::Integer(), LogicalType::Invalid());
}

TEST(ToPhysicalTypeTest, MapsEachKindToItsStorageType) {
  EXPECT_EQ(ToPhysicalType(LogicalType::Boolean().kind), PhysicalType::kBool);
  EXPECT_EQ(ToPhysicalType(LogicalType::TinyInt().kind), PhysicalType::kInt8);
  EXPECT_EQ(ToPhysicalType(LogicalType::SmallInt().kind), PhysicalType::kInt16);
  EXPECT_EQ(ToPhysicalType(LogicalType::Integer().kind), PhysicalType::kInt32);
  EXPECT_EQ(ToPhysicalType(LogicalType::BigInt().kind), PhysicalType::kInt64);
  EXPECT_EQ(ToPhysicalType(LogicalType::Float().kind), PhysicalType::kFloat32);
  EXPECT_EQ(ToPhysicalType(LogicalType::Double().kind), PhysicalType::kFloat64);
  EXPECT_EQ(ToPhysicalType(LogicalType::Varchar().kind),
            PhysicalType::kVarchar);
}

TEST(ToPhysicalTypeTest, InvalidStaysInvalid) {
  EXPECT_EQ(ToPhysicalType(LogicalType::Kind::kInvalid),
            PhysicalType::kInvalid);
}

TEST(ToPhysicalTypeTest, EveryValidKindHasAStorageType) {
  for (uint8_t raw = 1;
       raw < static_cast<uint8_t>(LogicalType::Kind::kLogicalTypeSize); ++raw) {
    EXPECT_NE(ToPhysicalType(static_cast<LogicalType::Kind>(raw)),
              PhysicalType::kInvalid);
  }
}

TEST(DispatchPhysicalTypeTest, SelectsTheCppTypeForTheTag) {
  EXPECT_TRUE(DispatchPhysicalType(
      PhysicalType::kBool, []<PhysicalType P>(PhysicalTypeTraits<P>) {
        return std::is_same_v<typename PhysicalTypeTraits<P>::CppType, uint8_t>;
      }));
  EXPECT_TRUE(DispatchPhysicalType(
      PhysicalType::kInt32, []<PhysicalType P>(PhysicalTypeTraits<P>) {
        return std::is_same_v<typename PhysicalTypeTraits<P>::CppType, int32_t>;
      }));
  EXPECT_TRUE(DispatchPhysicalType(
      PhysicalType::kFloat64, []<PhysicalType P>(PhysicalTypeTraits<P>) {
        return std::is_same_v<typename PhysicalTypeTraits<P>::CppType, double>;
      }));
  EXPECT_TRUE(DispatchPhysicalType(
      PhysicalType::kVarchar, []<PhysicalType P>(PhysicalTypeTraits<P>) {
        return std::is_same_v<typename PhysicalTypeTraits<P>::CppType, Strand>;
      }));
}

TEST(DispatchPhysicalTypeTest, ReportsFixedWidthForEverythingButVarchar) {
  for (const PhysicalType type :
       {PhysicalType::kBool, PhysicalType::kInt8, PhysicalType::kInt16,
        PhysicalType::kInt32, PhysicalType::kInt64, PhysicalType::kFloat32,
        PhysicalType::kFloat64}) {
    EXPECT_TRUE(DispatchPhysicalType(
        type, [](auto traits) { return decltype(traits)::kFixedWidth; }));
  }

  EXPECT_FALSE(DispatchPhysicalType(PhysicalType::kVarchar, [](auto traits) {
    return decltype(traits)::kFixedWidth;
  }));
}

TEST(DispatchPhysicalTypeTest, PropagatesTheLambdaReturnValue) {
  EXPECT_EQ(DispatchPhysicalType(
                PhysicalType::kInt64,
                [](auto traits) { return decltype(traits)::kByteWidth * 2; }),
            16u);
}

TEST(ByteWidthOfTest, MatchesTheUnderlyingStorageSize) {
  EXPECT_EQ(ByteWidthOf(PhysicalType::kBool), sizeof(uint8_t));
  EXPECT_EQ(ByteWidthOf(PhysicalType::kInt8), sizeof(int8_t));
  EXPECT_EQ(ByteWidthOf(PhysicalType::kInt16), sizeof(int16_t));
  EXPECT_EQ(ByteWidthOf(PhysicalType::kInt32), sizeof(int32_t));
  EXPECT_EQ(ByteWidthOf(PhysicalType::kInt64), sizeof(int64_t));
  EXPECT_EQ(ByteWidthOf(PhysicalType::kFloat32), sizeof(float));
  EXPECT_EQ(ByteWidthOf(PhysicalType::kFloat64), sizeof(double));
  EXPECT_EQ(ByteWidthOf(PhysicalType::kVarchar), sizeof(Strand));
}

TEST(ByteWidthOfTest, IsUsableInConstantEvaluation) {
  static_assert(ByteWidthOf(PhysicalType::kInt32) == 4);
  static_assert(ByteWidthOf(PhysicalType::kVarchar) == 16);
  SUCCEED();
}

TEST(TypeSystemTest, FullPathFromLogicalKindToByteWidth) {
  EXPECT_EQ(ByteWidthOf(ToPhysicalType(LogicalType::Kind::kBoolean)), 1u);
  EXPECT_EQ(ByteWidthOf(ToPhysicalType(LogicalType::Kind::kSmallInt)), 2u);
  EXPECT_EQ(ByteWidthOf(ToPhysicalType(LogicalType::Kind::kInteger)), 4u);
  EXPECT_EQ(ByteWidthOf(ToPhysicalType(LogicalType::Kind::kBigInt)), 8u);
  EXPECT_EQ(ByteWidthOf(ToPhysicalType(LogicalType::Kind::kVarchar)), 16u);
}

TEST(StringViewTest, HasTheIntendedLayout) {
  static_assert(sizeof(Strand) == 16);
  static_assert(alignof(Strand) == 8);
  static_assert(std::is_trivially_copyable_v<Strand>);
  static_assert(std::is_trivially_destructible_v<Strand>);
  SUCCEED();
}

TEST(LogicalTypeTest, HasTheIntendedLayout) {
  static_assert(sizeof(LogicalType) == 4);
  static_assert(std::is_trivially_copyable_v<LogicalType>);
  SUCCEED();
}

struct PhysicalTypeTraitsStringifyCase {
  std::string name;
  PhysicalType type;
  std::string_view cpp_type;
  bool fixed_width;
  size_t byte_width;
};

class PhysicalTypeTraitsStringifyTest
    : public TestWithParam<PhysicalTypeTraitsStringifyCase> {};

TEST_P(PhysicalTypeTraitsStringifyTest, MatchesFieldsForTheDispatchedType) {
  const auto& [name, type, cpp_type, fixed_width, byte_width] = GetParam();

  EXPECT_THAT(DispatchPhysicalType(
                  type, [](auto traits) { return pulse::ToString(traits); }),
              Eq(pulse::strings::Cat("PhysicalTypeTraits<", type, ">{.CppType=",
                                     cpp_type, ",.kFixedWidth=", fixed_width,
                                     ",.kByteWidth=", byte_width, "}")));
}

INSTANTIATE_TEST_SUITE_P(
    Types, PhysicalTypeTraitsStringifyTest,
    ValuesIn<PhysicalTypeTraitsStringifyCase>({
        {.name = "Bool",
         .type = PhysicalType::kBool,
         .cpp_type = "uint8_t",
         .fixed_width = true,
         .byte_width = 1},
        {.name = "Int8",
         .type = PhysicalType::kInt8,
         .cpp_type = "int8_t",
         .fixed_width = true,
         .byte_width = 1},
        {.name = "Int16",
         .type = PhysicalType::kInt16,
         .cpp_type = "int16_t",
         .fixed_width = true,
         .byte_width = 2},
        {.name = "Int32",
         .type = PhysicalType::kInt32,
         .cpp_type = "int32_t",
         .fixed_width = true,
         .byte_width = 4},
        {.name = "Int64",
         .type = PhysicalType::kInt64,
         .cpp_type = "int64_t",
         .fixed_width = true,
         .byte_width = 8},
        {.name = "Float32",
         .type = PhysicalType::kFloat32,
         .cpp_type = "float",
         .fixed_width = true,
         .byte_width = 4},
        {.name = "Float64",
         .type = PhysicalType::kFloat64,
         .cpp_type = "double",
         .fixed_width = true,
         .byte_width = 8},
        {.name = "Varchar",
         .type = PhysicalType::kVarchar,
         .cpp_type = "scythe::Strand",
         .fixed_width = false,
         .byte_width = 16},
    }),
    [](const TestParamInfo<PhysicalTypeTraitsStringifyCase>& info) {
      return info.param.name;
    });

}  // namespace

}  // namespace scythe
