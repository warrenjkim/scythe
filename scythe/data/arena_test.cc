#include "scythe/data/arena.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "pulse/core/stringify.h"
#include "pulse/strings/cat.h"
#include "scythe/data/strand.h"

namespace scythe {

namespace {

using ::testing::ContainsRegex;
using ::testing::Eq;
using ::testing::MatchesRegex;
using ::testing::Ne;
using ::testing::Not;
using ::testing::NotNull;

inline constexpr std::string_view kAddress = R"re(0x[0-9a-f]+)re";

TEST(ArenaTest, AllocateReturnsUsableStorage) {
  Arena arena(/*block_size=*/64);

  uint8_t* data = arena.Allocate(/*bytes=*/16);
  ASSERT_THAT(data, NotNull());

  std::memset(data, 0xab, 16);

  for (size_t i = 0; i < 16; ++i) {
    EXPECT_THAT(data[i], Eq(0xab));
  }
}

TEST(ArenaTest, AllocationsBumpWithinABlock) {
  Arena arena(/*block_size=*/64);

  uint8_t* first = arena.Allocate(/*bytes=*/16);

  EXPECT_THAT(arena.Allocate(/*bytes=*/16), Eq(first + 16));
}

TEST(ArenaTest, AllocationCrossingBlockBoundaryUsesNewBlock) {
  Arena arena(/*block_size=*/64);

  uint8_t* first = arena.Allocate(/*bytes=*/48);
  const size_t reserved = arena.BytesReserved();

  EXPECT_THAT(arena.Allocate(/*bytes=*/17), Ne(first + 48));
  EXPECT_THAT(arena.BytesReserved(), Eq(reserved + 64));
}

TEST(ArenaTest, OversizedAllocation) {
  Arena arena(/*block_size=*/64);

  uint8_t* first = arena.Allocate(/*bytes=*/16);
  uint8_t* oversized = arena.Allocate(/*bytes=*/65);

  EXPECT_THAT(arena.Allocate(/*bytes=*/16), Eq(first + 16));
  EXPECT_THAT(arena.BytesReserved(), Eq(64u + 65u));
  EXPECT_TRUE(oversized < first || oversized >= first + 64);
}

TEST(ArenaTest, StoreRoundTripsStrings) {
  Arena arena;

  for (const std::string& expected : {
           std::string(),
           std::string("short"),
           std::string(Arena::kBlockSize, 'x'),
           std::string(Arena::kBlockSize + 1, 'y'),
       }) {
    const Strand actual = arena.Store(/*bytes=*/expected);

    EXPECT_THAT(actual.size(), Eq(expected.size()));
    EXPECT_THAT(actual.string_view(), Eq(expected));
  }
}

TEST(ArenaTest, StoreInlinesShortStrings) {
  EXPECT_TRUE(Arena().Store(/*bytes=*/"short").Inlined());
}

TEST(ArenaTest, StoreDoesNotInlineLongStrings) {
  Arena arena;

  const std::string expected(Strand::kInlineCapacity + 1, 'x');
  const Strand actual = arena.Store(/*bytes=*/expected);

  EXPECT_FALSE(actual.Inlined());
  EXPECT_THAT(actual.string_view(), Eq(expected));
}

TEST(ArenaTest, StoreIsBinarySafe) {
  Arena arena;
  const std::string expected("a\0b\0c", 5);

  const Strand actual = arena.Store(/*bytes=*/expected);

  EXPECT_THAT(actual.size(), Eq(expected.size()));
  EXPECT_THAT(actual.string_view(), Eq(expected));
}

TEST(ArenaTest, ResetReusesRegularStorage) {
  Arena arena(/*block_size=*/64);

  (void)arena.Allocate(/*bytes=*/64);
  const size_t reserved = arena.BytesReserved();

  arena.Reset();

  EXPECT_THAT(arena.BytesReserved(), Eq(reserved));
}

TEST(ArenaTest, ResetFreesOversizedStorage) {
  Arena arena(/*block_size=*/64);
  const size_t base = arena.BytesReserved();

  (void)arena.Allocate(/*bytes=*/65);
  EXPECT_THAT(arena.BytesReserved(), Eq(base + 65));

  arena.Reset();

  EXPECT_THAT(arena.BytesReserved(), Eq(base));
}

TEST(ArenaTest, StoredViewsRemainValidUntilReset) {
  Arena arena(/*block_size=*/64);

  EXPECT_THAT(arena.Store(/*bytes=*/"first").string_view(), Eq("first"));
  EXPECT_THAT(arena.Store(/*bytes=*/"second").string_view(), Eq("second"));
}

TEST(ArenaTest, StoredViewsCanBeCreatedAgainAfterReset) {
  Arena arena(/*block_size=*/64);

  (void)arena.Store(/*bytes=*/"old");
  arena.Reset();

  EXPECT_THAT(arena.Store(/*bytes=*/"new").string_view(), Eq("new"));
}

TEST(ArenaStringifyTest, FreshArenaHasOneBlockAtStart) {
  EXPECT_THAT(
      pulse::ToString(Arena(/*block_size=*/64)),
      MatchesRegex(pulse::strings::Cat(
          R"(scythe::Arena\{\.curr_=)", kAddress, R"(,\.end_=)", kAddress,
          R"(,\.curr_block_=0,\.block_size_=64,\.blocks_=std::vector<scythe::AlignedBuffer>\{)",
          R"(scythe::AlignedBuffer\{\.data_=)", kAddress, R"(,\.size_=64\})",
          R"(\},\.oversized_blocks_=std::vector<scythe::AlignedBuffer>\{\}\})")));
}

TEST(ArenaStringifyTest, CurrPointerAdvancesAfterStoringNonInlineString) {
  Arena arena(/*block_size=*/64);
  const std::string before = pulse::ToString(arena);

  (void)arena.Store(/*bytes=*/std::string(20, 'a'));

  EXPECT_THAT(pulse::ToString(arena), Not(Eq(before)));
  EXPECT_THAT(pulse::ToString(arena), ContainsRegex(R"(\.curr_block_=0)"));
}

TEST(ArenaStringifyTest, OversizedStoreAddsOversizedBlockNotRegularBlock) {
  Arena arena(/*block_size=*/64);
  ASSERT_THAT(
      pulse::ToString(arena),
      ContainsRegex(
          R"(\.oversized_blocks_=std::vector<scythe::AlignedBuffer>\{\})"));

  (void)arena.Store(/*bytes=*/std::string(65, 'x'));

  EXPECT_THAT(pulse::ToString(arena), ContainsRegex(R"(\.curr_block_=0)"));
  EXPECT_THAT(
      pulse::ToString(arena),
      ContainsRegex(pulse::strings::Cat(
          R"(\.oversized_blocks_=std::vector<scythe::AlignedBuffer>\{scythe::AlignedBuffer\{\.data_=)",
          kAddress, R"(,\.size_=65\})")));
}

TEST(ArenaStringifyTest, ResetClearsOversizedBlocksKeepsRegularBlocks) {
  Arena arena(/*block_size=*/64);
  (void)arena.Store(/*bytes=*/std::string(65, 'x'));
  ASSERT_THAT(
      pulse::ToString(arena),
      ContainsRegex(pulse::strings::Cat(
          R"(\.oversized_blocks_=std::vector<scythe::AlignedBuffer>\{scythe::AlignedBuffer\{\.data_=)",
          kAddress, R"(,\.size_=65\})")));

  arena.Reset();

  EXPECT_THAT(
      pulse::ToString(arena),
      ContainsRegex(
          R"(\.oversized_blocks_=std::vector<scythe::AlignedBuffer>\{\})"));
  EXPECT_THAT(
      pulse::ToString(arena),
      ContainsRegex(pulse::strings::Cat(
          R"(\.blocks_=std::vector<scythe::AlignedBuffer>\{scythe::AlignedBuffer\{\.data_=)",
          kAddress, R"(,\.size_=64\})")));
}

TEST(ArenaStringifyTest, ReportsMultipleRegularBlocksAfterCrossingBoundary) {
  Arena arena(/*block_size=*/64);
  (void)arena.Allocate(/*bytes=*/48);
  (void)arena.Allocate(/*bytes=*/17);

  EXPECT_THAT(pulse::ToString(arena), ContainsRegex(R"(\.curr_block_=1)"));
  EXPECT_THAT(pulse::ToString(arena), ContainsRegex(pulse::strings::Cat(
                                          R"(scythe::AlignedBuffer\{\.data_=)",
                                          kAddress, R"(,\.size_=64\})")));
}

}  // namespace

}  // namespace scythe
