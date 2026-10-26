#include "scythe/data/bit_set.h"

#include <array>
#include <cstddef>

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "pulse/core/stringify.h"

namespace scythe {

namespace {

using ::testing::Eq;

TEST(BitSetTest, InitiallyClear) {
  BitSet bits(10);

  for (size_t i = 0; i < 10; i++) {
    EXPECT_FALSE(bits.Get(i));
  }

  EXPECT_THAT(bits.Count(), Eq(0u));
}

TEST(BitSetTest, SetAndUnset) {
  BitSet bits(10);

  bits.Set(2);
  bits.Set(7);

  EXPECT_TRUE(bits.Get(2));
  EXPECT_TRUE(bits.Get(7));

  for (size_t i : {0u, 1u, 3u, 4u, 5u, 6u, 8u, 9u}) {
    EXPECT_FALSE(bits.Get(i));
  }

  EXPECT_THAT(bits.Count(), Eq(2u));

  bits.Unset(2);

  EXPECT_FALSE(bits.Get(2));
  EXPECT_TRUE(bits.Get(7));
  EXPECT_THAT(bits.Count(), Eq(1u));
}

TEST(BitSetTest, SetAndUnsetAcrossWordBoundary) {
  BitSet bits(BitSet::kBitsPerWord + 2);

  bits.Set(BitSet::kBitsPerWord - 1);
  bits.Set(BitSet::kBitsPerWord);
  bits.Set(BitSet::kBitsPerWord + 1);

  EXPECT_TRUE(bits.Get(BitSet::kBitsPerWord - 1));
  EXPECT_TRUE(bits.Get(BitSet::kBitsPerWord));
  EXPECT_TRUE(bits.Get(BitSet::kBitsPerWord + 1));
  EXPECT_THAT(bits.Count(), Eq(3u));

  bits.Unset(BitSet::kBitsPerWord);

  EXPECT_TRUE(bits.Get(BitSet::kBitsPerWord - 1));
  EXPECT_FALSE(bits.Get(BitSet::kBitsPerWord));
  EXPECT_TRUE(bits.Get(BitSet::kBitsPerWord + 1));
  EXPECT_THAT(bits.Count(), Eq(2u));
}

TEST(BitSetTest, SetAll) {
  BitSet bits(10);

  bits.SetAll();

  for (size_t i = 0; i < 10; i++) {
    EXPECT_TRUE(bits.Get(i));
  }

  EXPECT_THAT(bits.Count(), Eq(10u));
}

TEST(BitSetTest, ClearAll) {
  BitSet bits(10);

  bits.SetAll();
  bits.ClearAll();

  for (size_t i = 0; i < 10; i++) {
    EXPECT_FALSE(bits.Get(i));
  }

  EXPECT_THAT(bits.Count(), Eq(0u));
}

TEST(BitSetTest, Not) {
  BitSet bits(10);

  bits.Set(2);
  bits.Set(7);
  bits.Not();

  for (size_t i = 0; i < 10; i++) {
    EXPECT_THAT(bits.Get(i), Eq(i != 2 && i != 7));
  }

  EXPECT_THAT(bits.Count(), Eq(8u));
}

TEST(BitSetTest, NotMasksUnusedBits) {
  BitSet bits(BitSet::kBitsPerWord + 3);

  bits.SetAll();
  bits.Not();

  EXPECT_THAT(bits.Count(), Eq(0u));
  for (size_t i = 0; i < BitSet::kBitsPerWord + 3; i++) {
    EXPECT_FALSE(bits.Get(i));
  }
}

TEST(BitSetTest, And) {
  BitSet lhs(10);
  BitSet rhs(10);

  for (size_t i : {1u, 3u, 5u, 7u}) {
    lhs.Set(i);
  }

  for (size_t i : {3u, 4u, 7u, 9u}) {
    rhs.Set(i);
  }

  lhs.And(rhs);

  for (size_t i : {3u, 7u}) {
    EXPECT_TRUE(lhs.Get(i));
  }

  for (size_t i : {0u, 1u, 2u, 4u, 5u, 6u, 8u, 9u}) {
    EXPECT_FALSE(lhs.Get(i));
  }

  EXPECT_THAT(lhs.Count(), Eq(2u));
}

TEST(BitSetTest, Or) {
  BitSet lhs(10);
  BitSet rhs(10);

  for (size_t i : {1u, 3u}) {
    lhs.Set(i);
  }

  for (size_t i : {3u, 7u}) {
    rhs.Set(i);
  }

  lhs.Or(rhs);

  for (size_t i : {1u, 3u, 7u}) {
    EXPECT_TRUE(lhs.Get(i));
  }

  EXPECT_THAT(lhs.Count(), Eq(3u));
}

TEST(BitSetTest, CountAcrossWords) {
  BitSet bits(BitSet::kBitsPerWord * 2 + 3);

  for (size_t i : std::array<size_t, 5>{
           0, BitSet::kBitsPerWord - 1, BitSet::kBitsPerWord,
           BitSet::kBitsPerWord * 2, BitSet::kBitsPerWord * 2 + 2}) {
    bits.Set(i);
  }

  EXPECT_THAT(bits.Count(), Eq(5u));
}

TEST(BitSetTest, SetAllExactWord) {
  BitSet bits(BitSet::kBitsPerWord);

  bits.SetAll();

  EXPECT_THAT(bits.Count(), Eq(BitSet::kBitsPerWord));
  for (size_t i = 0; i < BitSet::kBitsPerWord; i++) {
    EXPECT_TRUE(bits.Get(i));
  }
}

TEST(BitSetTest, SetAllMultipleWords) {
  constexpr size_t kSize = BitSet::kBitsPerWord * 2;
  BitSet bits(kSize);

  bits.SetAll();

  EXPECT_THAT(bits.Count(), Eq(kSize));
}

TEST(BitSetTest, ZeroSizeSetAllAndCount) {
  BitSet bits(0);

  bits.SetAll();

  EXPECT_THAT(bits.Count(), Eq(0u));
}

TEST(BitSetTest, TruncateWithinAWordDropsTrailingBits) {
  BitSet bits(BitSet::kBitsPerWord * 2);
  bits.SetAll();

  bits.Truncate(BitSet::kBitsPerWord + 3);

  EXPECT_THAT(bits.size(), Eq(BitSet::kBitsPerWord + 3));
  EXPECT_THAT(bits.Count(), Eq(BitSet::kBitsPerWord + 3));
}

TEST(BitSetTest, TruncateOnAWordBoundary) {
  BitSet bits(BitSet::kBitsPerWord * 2);
  bits.SetAll();

  bits.Truncate(BitSet::kBitsPerWord);

  EXPECT_THAT(bits.size(), Eq(BitSet::kBitsPerWord));
  EXPECT_THAT(bits.Count(), Eq(BitSet::kBitsPerWord));
}

TEST(BitSetTest, TruncateKeepsLeadingBits) {
  BitSet bits(10);
  bits.Set(1);
  bits.Set(8);

  bits.Truncate(5);

  EXPECT_TRUE(bits.Get(1));
  EXPECT_THAT(bits.Count(), Eq(1u));
}

TEST(BitSetTest, TruncateToZero) {
  BitSet bits(10);
  bits.SetAll();

  bits.Truncate(0);

  EXPECT_THAT(bits.size(), Eq(0u));
  EXPECT_THAT(bits.Count(), Eq(0u));
}

TEST(BitSetStringifyTest, ReportsBits) {
  BitSet bits(8);

  for (size_t i : {0u, 2u, 7u}) {
    bits.Set(i);
  }

  EXPECT_THAT(pulse::ToString(bits),
              Eq("scythe::BitSet{.size_=8,.bits_=10100001}"));
}

TEST(BitSetStringifyTest, ReportsBitsInOrder) {
  BitSet bits(10);

  for (size_t i : {1u, 4u, 9u}) {
    bits.Set(i);
  }

  EXPECT_THAT(pulse::ToString(bits),
              Eq("scythe::BitSet{.size_=10,.bits_=0100100001}"));
}

TEST(BitSetStringifyTest, Empty) {
  EXPECT_THAT(pulse::ToString(BitSet(0)),
              Eq("scythe::BitSet{.size_=0,.bits_=}"));
}

}  // namespace

}  // namespace scythe
