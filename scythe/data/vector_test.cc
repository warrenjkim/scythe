#include "scythe/data/vector.h"

#include <string>
#include <string_view>
#include <utility>

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "pulse/core/stringify.h"
#include "pulse/strings/cat.h"
#include "scythe/data/kernel_args.h"
#include "scythe/data/physical_types.h"
#include "scythe/data/vector_builder.h"
#include "scythe/schema/logical_types.h"

namespace scythe {

namespace {

using ::testing::ContainsRegex;
using ::testing::ElementsAre;
using ::testing::Eq;
using ::testing::MatchesRegex;
using ::testing::Not;

inline constexpr std::string_view kAddress = R"re(0x[0-9a-f]+)re";

TEST(VectorTest, ExposesSizeAndValuesByRow) {
  Vector vec = *std::move(VectorBuilder(LogicalType::BigInt())
                              .Append<physical::Int64>(10)
                              .Append<physical::Int64>(20)
                              .Append<physical::Int64>(30)
                              .Append<physical::Int64>(40));

  EXPECT_THAT(vec.size(), Eq(4u));
  EXPECT_THAT(vec.GetValue<physical::Int64>(0), Eq(10));
  EXPECT_THAT(vec.GetValue<physical::Int64>(3), Eq(40));
}

TEST(VectorTest, ReportsItsType) {
  Vector vec = *VectorBuilder(LogicalType::BigInt());

  EXPECT_THAT(vec.type(), Eq(LogicalType::BigInt()));
  EXPECT_THAT(vec.physical_type(), Eq(PhysicalType::kInt64));
}

TEST(VectorTest, MoveKeepsValues) {
  Vector vec = *std::move(VectorBuilder(LogicalType::Integer())
                              .Append<physical::Int32>(10)
                              .Append<physical::Int32>(20)
                              .Append<physical::Int32>(30));

  Vector moved = std::move(vec);

  EXPECT_THAT(moved.type(), Eq(LogicalType::Integer()));
  EXPECT_THAT(moved.size(), Eq(3u));
  EXPECT_THAT(moved.GetValue<physical::Int32>(1), Eq(20));
}

TEST(VectorTest, ArgsExposeValuesAndMask) {
  Vector vec = *std::move(VectorBuilder(LogicalType::Integer())
                              .Append<physical::Int32>(10)
                              .AppendNull()
                              .Append<physical::Int32>(30));

  KernelArgs<physical::Int32> args = vec.Args<physical::Int32>();

  EXPECT_THAT(args.values, ElementsAre(10, 0, 30));
  EXPECT_TRUE(args.mask.IsValid(0));
  EXPECT_TRUE(args.mask.IsNull(1));
  EXPECT_TRUE(args.mask.IsValid(2));
}

TEST(VectorStringifyTest, NonVarcharReportsTypeValuesAndNoArena) {
  EXPECT_THAT(
      pulse::ToString(*std::move(VectorBuilder(LogicalType::BigInt())
                                     .Append<physical::Int64>(10)
                                     .Append<physical::Int64>(20))),
      MatchesRegex(pulse::strings::Cat(
          R"(scythe::Vector\{\.type_=scythe::LogicalType\{\.kind=BIGINT,)",
          R"(\.precision=0,\.scale=0,\.flags=0\},\.size_=2,)",
          R"(\.values=\{10,20\},\.buffer_=)",
          R"(scythe::RefCounted<scythe::AlignedBuffer>\{\.ptr=)", kAddress,
          R"(,\.count=1\},\.mask_=)",
          R"(scythe::ValidityMask\{\.validity_=scythe::BitSet\{\.size_=2,\.bits_=11\}\},)",
          R"(\.arena_=nullptr\})")));
}

TEST(VectorStringifyTest, VarcharReportsRefCountedArena) {
  const std::string printed = pulse::ToString(
      *std::move(VectorBuilder(LogicalType::Varchar()).Append("hi")));

  EXPECT_THAT(printed, ContainsRegex(R"(\.kind=VARCHAR)"));
  EXPECT_THAT(printed, ContainsRegex(R"(\.size_=1)"));
  EXPECT_THAT(printed, ContainsRegex(R"(\.mask_=scythe::ValidityMask\{)"));
  EXPECT_THAT(printed,
              ContainsRegex(pulse::strings::Cat(
                  R"(\.arena_=scythe::RefCounted<scythe::Arena>\{\.ptr=)",
                  kAddress, R"(,\.count=[0-9]+\})")));
  EXPECT_THAT(printed, Not(ContainsRegex(R"(\.arena_=nullptr)")));
}

}  // namespace

}  // namespace scythe
