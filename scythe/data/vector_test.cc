#include "scythe/data/vector.h"

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "pulse/core/stringify.h"
#include "pulse/strings/cat.h"
#include "scythe/data/aligned_buffer.h"
#include "scythe/data/arena.h"
#include "scythe/data/kernel_args.h"
#include "scythe/data/physical_types.h"
#include "scythe/data/ref_counted.h"
#include "scythe/data/strand.h"
#include "scythe/data/validity_mask.h"
#include "scythe/schema/logical_types.h"

namespace scythe {

namespace {

using ::testing::ContainsRegex;
using ::testing::ElementsAre;
using ::testing::MatchesRegex;
using ::testing::Not;
using ::testing::SizeIs;

inline constexpr std::string_view kAddress = R"re(0x[0-9a-f]+)re";

// TODO(split into helper file)
template <PhysicalTag P>
RefCounted<AlignedBuffer> MakeFilledBuffer(
    std::initializer_list<typename P::CppType> values) {
  using ValueType = typename P::CppType;
  auto buffer =
      MakeRefCounted<AlignedBuffer>(values.size() * sizeof(ValueType));
  auto* raw = reinterpret_cast<ValueType*>(buffer->data());
  size_t i = 0;
  for (auto v : values) {
    raw[i++] = v;
  }

  return buffer;
}

struct VarcharBuffer {
  RefCounted<AlignedBuffer> buffer;
  RefCounted<Arena> arena;
};

VarcharBuffer MakeFilledVarcharBuffer(
    std::initializer_list<std::string_view> values) {
  auto arena = MakeRefCounted<Arena>();
  auto buffer = MakeRefCounted<AlignedBuffer>(values.size() * sizeof(Strand));
  auto* raw = reinterpret_cast<Strand*>(buffer->data());
  size_t i = 0;
  for (auto v : values) {
    raw[i++] = arena->Store(v);
  }

  return VarcharBuffer{std::move(buffer), std::move(arena)};
}

TEST(VectorTest, ExposesSizeAndValuesByRow) {
  RefCounted<AlignedBuffer> buffer =
      MakeFilledBuffer<physical::Int64>({10, 20, 30, 40});

  Vector vec(LogicalType::BigInt(), buffer, ValidityMask(4));

  EXPECT_EQ(vec.size(), 4u);
  EXPECT_EQ(vec.GetValue<physical::Int64>(0), 10);
  EXPECT_EQ(vec.GetValue<physical::Int64>(1), 20);
  EXPECT_EQ(vec.GetValue<physical::Int64>(2), 30);
  EXPECT_EQ(vec.GetValue<physical::Int64>(3), 40);
}

TEST(VectorTest, ReportsItsType) {
  Vector vec(LogicalType::BigInt(),
             MakeFilledBuffer<physical::Int64>({10, 20, 30}), ValidityMask(3));

  EXPECT_EQ(vec.type(), LogicalType::BigInt());
  EXPECT_EQ(vec.physical_type(), PhysicalType::kInt64);
}

TEST(VectorTest, InitiallyAllValuesAreValid) {
  Vector vec(LogicalType::BigInt(),
             MakeFilledBuffer<physical::Int64>({10, 20, 30}), ValidityMask(3));

  for (size_t i = 0; i < vec.size(); ++i) {
    EXPECT_TRUE(vec.IsValid(i));
  }
}

TEST(VectorTest, SizeCanBeLessThanBufferCapacity) {
  constexpr size_t kCapacity = 1024;
  constexpr size_t kRows = 3;
  auto buffer = MakeRefCounted<AlignedBuffer>(kCapacity * sizeof(int32_t));

  EXPECT_THAT(Vector(LogicalType::Integer(), buffer, ValidityMask(kRows)),
              SizeIs(kRows));
}

TEST(VectorTest, MoveKeepsValues) {
  Vector vec(LogicalType::Integer(),
             MakeFilledBuffer<physical::Int32>({10, 20, 30}), ValidityMask(3));

  Vector moved = std::move(vec);

  EXPECT_EQ(moved.type(), LogicalType::Integer());
  EXPECT_EQ(moved.size(), 3u);
  EXPECT_EQ(moved.GetValue<physical::Int32>(1), 20);
}

TEST(VectorTest, ArgsExposeValuesAndMask) {
  Vector vec(LogicalType::Integer(),
             MakeFilledBuffer<physical::Int32>({10, 20, 30}), ValidityMask(3));

  KernelArgs<physical::Int32> args = vec.Args<physical::Int32>();

  EXPECT_THAT(args.values, ElementsAre(10, 20, 30));
  EXPECT_TRUE(args.mask.AllValid());
}

TEST(VectorTest, VarcharInlineShortString) {
  auto [buffer, arena] = MakeFilledVarcharBuffer({"hi"});
  EXPECT_EQ(Vector(LogicalType::Varchar(), buffer, ValidityMask(1), arena)
                .GetValue<physical::Varchar>(0)
                .string_view(),
            "hi");
}

TEST(VectorTest, VarcharLongStringOwnedByArena) {
  std::string long_str(40, 'x');
  auto [buffer, arena] = MakeFilledVarcharBuffer({long_str});

  EXPECT_EQ(Vector(LogicalType::Varchar(), buffer, ValidityMask(1), arena)
                .GetValue<physical::Varchar>(0)
                .string_view(),
            long_str);
}

TEST(VectorStringifyTest, NonVarcharReportsTypeValuesAndNoArena) {
  EXPECT_THAT(
      pulse::ToString(Vector(LogicalType::BigInt(),
                             MakeFilledBuffer<physical::Int64>({10, 20}),
                             ValidityMask(2))),
      MatchesRegex(pulse::strings::Cat(
          R"(scythe::Vector\{\.type_=LogicalType\{\.kind=BIGINT,)",
          R"(\.precision=0,\.scale=0,\.flags=0\},\.size_=2,)",
          R"(\.values=\{10,20\},\.buffer_=)",
          R"(scythe::RefCounted<scythe::AlignedBuffer>\{\.ptr=)", kAddress,
          R"(,\.count=1\},\.mask_=)",
          R"(scythe::ValidityMask\{\.validity_=scythe::BitSet\{\.size_=2,\.bits_=11\}\},)",
          R"(\.arena_=nullptr\})")));
}

TEST(VectorStringifyTest, VarcharReportsRefCountedArena) {
  auto [buffer, arena] = MakeFilledVarcharBuffer({"hi"});

  const std::string printed = pulse::ToString(
      Vector(LogicalType::Varchar(), buffer, ValidityMask(1), arena));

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
