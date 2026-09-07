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
#include "scythe/data/ref_counted.h"
#include "scythe/data/strand.h"
#include "scythe/data/type_traits.h"
#include "scythe/schema/types.h"

namespace scythe {

namespace {

using ::testing::ContainsRegex;
using ::testing::MatchesRegex;
using ::testing::Not;
using ::testing::SizeIs;

inline constexpr std::string_view kAddress = R"re(0x[0-9a-f]+)re";

// TODO(split into helper file)
template <PhysicalType P>
RefCounted<AlignedBuffer> MakeFilledBuffer(
    std::initializer_list<typename PhysicalTypeTraits<P>::CppType> values) {
  using ValueType = typename PhysicalTypeTraits<P>::CppType;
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
      MakeFilledBuffer<PhysicalType::kInt64>({10, 20, 30, 40});

  Vector<PhysicalType::kInt64> vec(buffer, 4);

  EXPECT_EQ(vec.size(), 4u);
  EXPECT_EQ(vec.GetValue(0), 10);
  EXPECT_EQ(vec.GetValue(1), 20);
  EXPECT_EQ(vec.GetValue(2), 30);
  EXPECT_EQ(vec.GetValue(3), 40);
}

TEST(VectorTest, InitiallyAllValuesAreValid) {
  Vector<PhysicalType::kInt64> vec(
      MakeFilledBuffer<PhysicalType::kInt64>({10, 20, 30}), 3);

  for (size_t i = 0; i < vec.size(); ++i) {
    EXPECT_TRUE(vec.IsValid(i));
  }
}

TEST(VectorTest, SizeCanBeLessThanBufferCapacity) {
  constexpr size_t kCapacity = 1024;
  constexpr size_t kRows = 3;
  auto buffer = MakeRefCounted<AlignedBuffer>(kCapacity * sizeof(int32_t));

  EXPECT_THAT(Vector<PhysicalType::kInt32>(buffer, kRows), SizeIs(kRows));
}

TEST(VectorTest, SharedBufferKeepsBytesAliveAfterSourceHandleDrops) {
  Vector<PhysicalType::kInt32> vec(
      MakeFilledBuffer<PhysicalType::kInt32>({10, 20, 30}), 3);

  EXPECT_EQ(vec.size(), 3u);
  EXPECT_EQ(vec.GetValue(0), 10);
  EXPECT_EQ(vec.GetValue(1), 20);
  EXPECT_EQ(vec.GetValue(2), 30);
}

TEST(VectorTest, VarcharInlineShortString) {
  auto [buffer, arena] = MakeFilledVarcharBuffer({"hi"});
  EXPECT_EQ(Vector<PhysicalType::kVarchar>(buffer, arena, 1)
                .GetValue(0)
                .string_view(),
            "hi");
}

TEST(VectorTest, VarcharLongStringOwnedByArena) {
  std::string long_str(40, 'x');
  auto [buffer, arena] = MakeFilledVarcharBuffer({long_str});

  EXPECT_EQ(Vector<PhysicalType::kVarchar>(buffer, arena, 1)
                .GetValue(0)
                .string_view(),
            long_str);
}

TEST(VectorStringifyTest, NonVarcharReportsSizeStorageAndNoArena) {
  EXPECT_THAT(
      pulse::ToString(Vector<PhysicalType::kInt64>(
          MakeFilledBuffer<PhysicalType::kInt64>({10, 20}), 2)),
      MatchesRegex(pulse::strings::Cat(
          R"(scythe::Vector<)", PhysicalType::kInt64,
          R"(>\{\.size_=2,\.storage_=scythe::internal::FlatStorage\{\.buffer=)",
          R"(scythe::RefCounted<scythe::AlignedBuffer>\{\.ptr=)", kAddress,
          R"(,\.count=1\},\.view=scythe::BufferView<)", PhysicalType::kInt64,
          R"(>\{\.data=\{10,20\},\.count=2\},\.mask=)",
          R"(scythe::ValidityMask\{\.validity_=scythe::BitSet\{\.size_=2,\.bits_=11\}\}\},)",
          R"(\.arena_=scythe::internal::NoArena\{\}\})")));
}

TEST(VectorStringifyTest, VarcharReportsRefCountedArenaNotNoArena) {
  auto [buffer, arena] = MakeFilledVarcharBuffer({"hi"});

  const std::string printed =
      pulse::ToString(Vector<PhysicalType::kVarchar>(buffer, arena, 1));

  EXPECT_THAT(printed, ContainsRegex(R"(\.size_=1)"));
  EXPECT_THAT(printed, ContainsRegex(R"(\.mask=scythe::ValidityMask\{)"));
  EXPECT_THAT(printed,
              ContainsRegex(pulse::strings::Cat(
                  R"(\.arena_=scythe::RefCounted<scythe::Arena>\{\.ptr=)",
                  kAddress, R"(,\.count=[0-9]+\})")));
  EXPECT_THAT(printed, Not(ContainsRegex(R"(scythe::internal::NoArena\{\})")));
}

TEST(VectorStringifyTest, ReflectsFlatStorageValuesInOrder) {
  EXPECT_THAT(pulse::ToString(Vector<PhysicalType::kInt32>(
                  MakeFilledBuffer<PhysicalType::kInt32>({1, 2, 3}), 3)),
              ContainsRegex(R"(\{\.data=\{1,2,3\},\.count=3\})"));
}

}  // namespace

}  // namespace scythe
