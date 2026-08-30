#include "scythe/data/aligned_buffer.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <utility>

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "pulse/core/stringify.h"

namespace scythe {

namespace {

using ::testing::Eq;
using ::testing::HasSubstr;
using ::testing::Ne;
using ::testing::NotNull;
using ::testing::TestParamInfo;
using ::testing::TestWithParam;
using ::testing::ValuesIn;

struct AlignedBufferSizeCase {
  std::string name;
  size_t size;
};

class AlignedBufferSizeTest : public TestWithParam<AlignedBufferSizeCase> {};

TEST_P(AlignedBufferSizeTest, DataIsNonNullSizedAndCachelineAligned) {
  AlignedBuffer buffer(/*size=*/GetParam().size);

  ASSERT_THAT(buffer.data(), NotNull());
  EXPECT_THAT(buffer.size(), Eq(GetParam().size));
  EXPECT_THAT(
      reinterpret_cast<uintptr_t>(buffer.data()) % AlignedBuffer::kAlignment,
      Eq(0u));
}

INSTANTIATE_TEST_SUITE_P(
    Sizes, AlignedBufferSizeTest,
    ValuesIn<AlignedBufferSizeCase>({
        {.name = "Zero", .size = 0},
        {.name = "BelowAlignment", .size = 1},
        {.name = "ExactlyAtAlignment", .size = AlignedBuffer::kAlignment},
        {.name = "AboveAlignment", .size = AlignedBuffer::kAlignment + 1},
        {.name = "MultipleBlocks", .size = AlignedBuffer::kAlignment * 4},
    }),
    [](const TestParamInfo<AlignedBufferSizeCase>& info) {
      return info.param.name;
    });

TEST(AlignedBufferTest, DataIsWritableAndReadableAcrossFullRequestedSize) {
  AlignedBuffer buffer(/*size=*/128);

  std::memset(buffer.data(), 0xcd, buffer.size());

  for (size_t i = 0; i < buffer.size(); ++i) {
    EXPECT_THAT(buffer.data()[i], Eq(0xcd));
  }
}

TEST(AlignedBufferTest, MoveConstructionTransfersOwnership) {
  AlignedBuffer source(/*size=*/64);
  uint8_t* original_data = source.data();

  AlignedBuffer moved(std::move(source));

  EXPECT_THAT(moved.data(), Eq(original_data));
  EXPECT_THAT(moved.size(), Eq(64u));
  EXPECT_THAT(source.data(), Eq(nullptr));
  EXPECT_THAT(source.size(), Eq(0u));
}

TEST(AlignedBufferTest, MoveAssignmentTransfersOwnershipAndFreesPrevious) {
  AlignedBuffer source(/*size=*/64);
  uint8_t* original_data = source.data();
  AlignedBuffer target(/*size=*/16);

  target = std::move(source);

  EXPECT_THAT(target.data(), Eq(original_data));
  EXPECT_THAT(target.size(), Eq(64u));
  EXPECT_THAT(source.data(), Eq(nullptr));
  EXPECT_THAT(source.size(), Eq(0u));
}

TEST(AlignedBufferStringifyTest, ReportsSizeAndNonNullAddress) {
  EXPECT_THAT(pulse::ToString(AlignedBuffer(/*size=*/128)),
              HasSubstr("AlignedBuffer{size=128, data=0x"));
}

TEST(AlignedBufferStringifyTest, DiffersAcrossTwoLiveBuffersAtDifferentSizes) {
  AlignedBuffer small(/*size=*/16);
  AlignedBuffer large(/*size=*/256);

  EXPECT_THAT(pulse::ToString(small), Ne(pulse::ToString(large)));
}

}  // namespace

}  // namespace scythe
