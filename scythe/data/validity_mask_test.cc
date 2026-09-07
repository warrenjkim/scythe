#include "scythe/data/validity_mask.h"

#include <cstddef>

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "pulse/core/stringify.h"

namespace scythe {

namespace {

using ::testing::Eq;

TEST(ValidityMaskTest, InitiallyValid) {
  ValidityMask mask(10);

  for (size_t i = 0; i < 10; i++) {
    EXPECT_TRUE(mask.IsValid(i));
    EXPECT_FALSE(mask.IsNull(i));
  }

  EXPECT_THAT(mask.CountValid(), Eq(10u));
}

TEST(ValidityMaskTest, SetNullAndValid) {
  ValidityMask mask(10);

  mask.SetNull(2);
  mask.SetNull(7);

  EXPECT_TRUE(mask.IsNull(2));
  EXPECT_TRUE(mask.IsNull(7));
  for (size_t i : {0u, 1u, 3u, 4u, 5u, 6u, 8u, 9u}) {
    EXPECT_TRUE(mask.IsValid(i));
  }
  EXPECT_THAT(mask.CountValid(), Eq(8u));

  mask.SetValid(2);

  EXPECT_TRUE(mask.IsValid(2));
  EXPECT_TRUE(mask.IsNull(7));
  EXPECT_THAT(mask.CountValid(), Eq(9u));
}

TEST(ValidityMaskTest, SetAllValid) {
  ValidityMask mask(10);

  mask.SetNull(2);
  mask.SetNull(7);
  mask.SetAllValid();

  for (size_t i = 0; i < 10; i++) {
    EXPECT_TRUE(mask.IsValid(i));
  }

  EXPECT_THAT(mask.CountValid(), Eq(10u));
}

TEST(ValidityMaskTest, SetAllNull) {
  ValidityMask mask(10);

  mask.SetAllNull();

  for (size_t i = 0; i < 10; i++) {
    EXPECT_TRUE(mask.IsNull(i));
  }

  EXPECT_THAT(mask.CountValid(), Eq(0u));
}

TEST(ValidityMaskTest, And) {
  ValidityMask lhs(10);
  ValidityMask rhs(10);

  for (size_t i : {1u, 3u, 5u, 7u}) {
    lhs.SetNull(i);
  }

  for (size_t i : {3u, 4u, 7u, 9u}) {
    rhs.SetNull(i);
  }

  lhs.And(rhs);

  for (size_t i : {0u, 2u, 6u, 8u}) {
    EXPECT_TRUE(lhs.IsValid(i));
  }

  for (size_t i : {1u, 3u, 4u, 5u, 7u, 9u}) {
    EXPECT_TRUE(lhs.IsNull(i));
  }

  EXPECT_THAT(lhs.CountValid(), Eq(4u));
}

TEST(ValidityMaskTest, ZeroSize) {
  ValidityMask mask(0);

  EXPECT_THAT(mask.CountValid(), Eq(0u));
}

TEST(ValidityMaskStringifyTest, ReportsValidity) {
  ValidityMask mask(8);

  for (size_t i : {0u, 2u, 7u}) {
    mask.SetNull(i);
  }

  EXPECT_THAT(pulse::ToString(mask),
              Eq("scythe::ValidityMask{.validity_=scythe::BitSet{.size_=8,."
                 "bits_=01011110}}"));
}

TEST(ValidityMaskStringifyTest, Empty) {
  EXPECT_THAT(
      pulse::ToString(ValidityMask(0)),
      Eq("scythe::ValidityMask{.validity_=scythe::BitSet{.size_=0,.bits_=}}"));
}

}  // namespace

}  // namespace scythe
