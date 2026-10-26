#include "scythe/data/vector_builder.h"

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "scythe/data/physical_types.h"
#include "scythe/data/vector.h"
#include "scythe/schema/logical_types.h"

namespace scythe {

namespace {

using ::testing::ElementsAre;
using ::testing::Eq;

template <PhysicalTag P>
auto Rows(const Vector& vec) {
  constexpr bool kVarchar = std::same_as<P, physical::Varchar>;
  using Row = std::conditional_t<kVarchar, std::string, typename P::CppType>;

  std::vector<std::optional<Row>> rows;
  rows.reserve(vec.size());
  for (size_t i = 0; i < vec.size(); i++) {
    if (!vec.IsValid(i)) {
      rows.push_back(std::nullopt);
    } else if constexpr (kVarchar) {
      rows.push_back(std::string(vec.GetValue<P>(i).string_view()));
    } else {
      rows.push_back(vec.GetValue<P>(i));
    }
  }

  return rows;
}

TEST(VectorBuilderTest, Append) {
  Vector vec = *std::move(VectorBuilder(LogicalType::Integer())
                              .Append<physical::Int32>(10)
                              .Append<physical::Int32>(20)
                              .Append<physical::Int32>(30));

  EXPECT_THAT(vec.type(), Eq(LogicalType::Integer()));
  EXPECT_THAT(Rows<physical::Int32>(vec), ElementsAre(10, 20, 30));
  EXPECT_TRUE(vec.Args<physical::Int32>().mask.AllValid());
}

TEST(VectorBuilderTest, AppendNull) {
  Vector vec = *std::move(VectorBuilder(LogicalType::BigInt())
                              .Append<physical::Int64>(7)
                              .AppendNull()
                              .Append<physical::Int64>(9));

  EXPECT_THAT(Rows<physical::Int64>(vec), ElementsAre(7, std::nullopt, 9));
  EXPECT_THAT(vec.Args<physical::Int64>().values, ElementsAre(7, 0, 9));
}

TEST(VectorBuilderTest, VarcharNull) {
  Vector vec = *std::move(VectorBuilder(LogicalType::Varchar()).AppendNull());

  EXPECT_THAT(Rows<physical::Varchar>(vec), ElementsAre(std::nullopt));
  EXPECT_THAT(vec.GetValue<physical::Varchar>(0).string_view(), Eq(""));
}

TEST(VectorBuilderTest, VarcharOutlivesBuilder) {
  const std::string long_str(40, 'x');

  Vector vec = *std::move(
      VectorBuilder(LogicalType::Varchar()).Append("hi").Append(long_str));

  EXPECT_THAT(Rows<physical::Varchar>(vec), ElementsAre("hi", long_str));
}

TEST(VectorBuilderTest, Empty) {
  Vector vec = *VectorBuilder(LogicalType::Double());

  EXPECT_THAT(vec.size(), Eq(0u));
}

TEST(VectorBuilderTest, FillsToCapacity) {
  VectorBuilder builder = VectorBuilder(LogicalType::SmallInt());
  for (size_t i = 0; i < Vector::kCapacity; i++) {
    builder.Append<physical::Int16>(static_cast<int16_t>(i % 100));
  }

  Vector vec = *std::move(builder);

  EXPECT_THAT(vec.size(), Eq(Vector::kCapacity));
  EXPECT_THAT(vec.GetValue<physical::Int16>(Vector::kCapacity - 1),
              Eq(static_cast<int16_t>((Vector::kCapacity - 1) % 100)));
  EXPECT_TRUE(vec.Args<physical::Int16>().mask.AllValid());
}

}  // namespace

}  // namespace scythe
