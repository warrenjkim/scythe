#include "scythe/schema/type_traits.h"

#include <cstdint>
#include <type_traits>

#include "gtest/gtest.h"
#include "scythe/schema/string_view.h"
#include "scythe/schema/types.h"

namespace scythe {

namespace {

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
        return std::is_same_v<typename PhysicalTypeTraits<P>::CppType,
                              StringView>;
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
  EXPECT_EQ(ByteWidthOf(PhysicalType::kVarchar), sizeof(StringView));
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
  static_assert(sizeof(StringView) == 16);
  static_assert(alignof(StringView) == 8);
  static_assert(std::is_trivially_copyable_v<StringView>);
  static_assert(std::is_trivially_destructible_v<StringView>);
  SUCCEED();
}

TEST(LogicalTypeTest, HasTheIntendedLayout) {
  static_assert(sizeof(LogicalType) == 4);
  static_assert(std::is_trivially_copyable_v<LogicalType>);
  SUCCEED();
}

}  // namespace

}  // namespace scythe
