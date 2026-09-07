#include "scythe/data/selection_vector.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "pulse/core/stringify.h"
#include "pulse/strings/cat.h"

namespace scythe {

namespace {

using ::testing::ElementsAre;
using ::testing::Eq;
using ::testing::IsEmpty;
using ::testing::MatchesRegex;

inline constexpr std::string_view kAddress = R"re(0x[0-9a-f]+)re";

TEST(SelectionVectorTest, StartsEmpty) {
  SelectionVector sel(8);
  EXPECT_THAT(sel.count(), Eq(0));
  EXPECT_THAT(sel.indices(), IsEmpty());
}

TEST(SelectionVectorTest, IndicesExposesCommittedPrefix) {
  SelectionVector sel(8);
  uint32_t* dst = sel.data();
  dst[0] = 1;
  dst[1] = 3;
  dst[2] = 4;
  sel.set_count(3);

  EXPECT_THAT(sel.count(), Eq(3));
  EXPECT_THAT(sel.indices(), ElementsAre(1, 3, 4));
}

TEST(SelectionVectorTest, IndicesHidesScratchBeyondCount) {
  SelectionVector sel(8);
  uint32_t* dst = sel.data();
  dst[0] = 1;
  dst[1] = 99;
  sel.set_count(1);

  EXPECT_THAT(sel.indices(), ElementsAre(1));
}

TEST(SelectionVectorTest, BranchFreeCompactionCommitsOnlyMatches) {
  constexpr std::array<int32_t, 5> kValues = {5, 12, 20, 7, 30};
  SelectionVector sel(std::size(kValues));

  uint32_t* dst = sel.data();
  size_t n = 0;
  for (size_t i = 0; i < std::size(kValues); ++i) {
    dst[n] = static_cast<uint32_t>(i);
    n += (kValues[i] < 10);
  }

  sel.set_count(n);

  EXPECT_THAT(sel.indices(), ElementsAre(0, 3));
}

TEST(SelectionVectorTest, SetCountShrinksVisibleRange) {
  SelectionVector sel(4);
  uint32_t* dst = sel.data();
  dst[0] = 2;
  dst[1] = 5;
  sel.set_count(2);
  ASSERT_THAT(sel.indices(), ElementsAre(2, 5));

  sel.set_count(1);
  EXPECT_THAT(sel.indices(), ElementsAre(2));
}

TEST(SelectionVectorTest, DataIsFourByteAligned) {
  SelectionVector sel(16);
  EXPECT_THAT(reinterpret_cast<uintptr_t>(sel.data()) % alignof(uint32_t),
              Eq(0));
}

TEST(SelectionVectorTest, Stringify) {
  SelectionVector sel(4);
  sel.data()[0] = 2;
  sel.set_count(1);

  EXPECT_THAT(pulse::ToString(sel),
              MatchesRegex(pulse::strings::Cat(
                  R"re(scythe::SelectionVector\{\.indices_=)re",
                  R"re(scythe::RefCounted<scythe::AlignedBuffer>\{\.ptr=)re",
                  kAddress, R"re(,\.count=1\},\.capacity_=4,\.count_=1\})re")));
}

}  // namespace

}  // namespace scythe
