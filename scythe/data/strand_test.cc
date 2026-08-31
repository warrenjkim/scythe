#include "scythe/data/strand.h"

#include <string>
#include <string_view>

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "pulse/core/stringify.h"
#include "pulse/strings/cat.h"

namespace scythe {

namespace {

static_assert(sizeof(Strand) == 16, "Strand must stay 16 bytes (Umbra-style)");
static_assert(Strand::kInlineCapacity == 12,
              "SSO threshold is sizeof(LargeStrand) - sizeof(uint32_t) = 12");

using ::testing::Eq;
using ::testing::IsTrue;
using ::testing::MatchesRegex;
using ::testing::TestParamInfo;
using ::testing::TestWithParam;
using ::testing::ValuesIn;

inline constexpr std::string_view kAddress = R"re(0x[0-9a-f]+)re";

struct StrandSizeTestCase {
  std::string name;
  std::string value;
  bool expect_inlined;
};

class StrandSizeTest : public TestWithParam<StrandSizeTestCase> {};

TEST_P(StrandSizeTest, InlinedFlagAndRoundTrip) {
  const auto& [name, value, expect_inlined] = GetParam();
  Strand s(value.data(), value.size());
  EXPECT_THAT(s.Inlined(), Eq(expect_inlined));
  EXPECT_THAT(s.Size(), Eq(value.size()));
  EXPECT_THAT(s.string_view(), Eq(value));
  if (!expect_inlined) {
    EXPECT_THAT(s.Data(), Eq(value.data()));
  }
}

INSTANTIATE_TEST_SUITE_P(
    Sizes, StrandSizeTest,
    ValuesIn<StrandSizeTestCase>(
        {{.name = "Empty", .value = "", .expect_inlined = true},
         {.name = "Short", .value = "hi", .expect_inlined = true},
         {.name = "ExactlyAtCapacity",
          .value = std::string(Strand::kInlineCapacity, 'x'),
          .expect_inlined = true},
         {.name = "OneByteOverCapacity",
          .value = std::string(Strand::kInlineCapacity + 1, 'y'),
          .expect_inlined = false},
         {.name = "Long",
          .value = std::string(40, 'z'),
          .expect_inlined = false}}),
    [](const TestParamInfo<StrandSizeTestCase>& info) {
      return info.param.name;
    });

TEST(StrandTest, InlinedDataSurvivesSourceDestruction) {
  Strand s;
  {
    std::string temp = "temporary";
    s = Strand(temp.data(), temp.size());
  }

  EXPECT_THAT(s.Inlined(), IsTrue());
  EXPECT_THAT(s.string_view(), Eq("temporary"));
}

TEST(StrandTest, NonInlinedRequiresSourceToOutlive) {
  std::string long_str(40, 'w');
  EXPECT_THAT(Strand(long_str.data(), long_str.size()).string_view(),
              Eq(long_str));
}

struct StrandEqualityCase {
  std::string name;
  std::string lhs;
  std::string rhs;
  bool expect_equal;
};

class StrandEqualityTest : public TestWithParam<StrandEqualityCase> {};

TEST_P(StrandEqualityTest, Compare) {
  const auto& [name, lhs, rhs, expect_equal] = GetParam();
  EXPECT_THAT(
      (Strand(lhs.data(), lhs.size()) == Strand(rhs.data(), rhs.size())),
      Eq(expect_equal));
}

INSTANTIATE_TEST_SUITE_P(Cases, StrandEqualityTest,
                         ValuesIn<StrandEqualityCase>(
                             {{.name = "InlineSameContent",
                               .lhs = "hello",
                               .rhs = "hello",
                               .expect_equal = true},
                              {.name = "InlineDifferentContent",
                               .lhs = "hello",
                               .rhs = "world",
                               .expect_equal = false},
                              {.name = "InlineDifferentSize",
                               .lhs = "hi",
                               .rhs = "hey",
                               .expect_equal = false},
                              {.name = "NonInlineSameContentDifferentBuffers",
                               .lhs = std::string(40, 'q'),
                               .rhs = std::string(40, 'q'),
                               .expect_equal = true},
                              {.name = "NonInlineDifferentContent",
                               .lhs = std::string(40, 'q'),
                               .rhs = std::string(40, 'p'),
                               .expect_equal = false},
                              {.name = "AcrossInlineBoundary",
                               .lhs = std::string(12, 'a'),
                               .rhs = std::string(13, 'a'),
                               .expect_equal = false}}),
                         [](const TestParamInfo<StrandEqualityCase>& info) {
                           return info.param.name;
                         });

TEST(StrandTest, StringifyInlined) {
  EXPECT_THAT(pulse::Stringify<Strand>::ToString(Strand("hi", 2)),
              Eq("Strand{.sso_=SmallStrand{.size=2,.data=\"hi\"}}"));
}

TEST(StrandTest, StringifyNonInlined) {
  std::string long_str(13, 'x');
  EXPECT_THAT(pulse::ToString(Strand(long_str.data(), long_str.size())),
              Eq("Strand{.str_=LargeStrand{.size=13,.prefix=\"xxxx\",.ptr="
                 "\"xxxxxxxxxxxxx\"}}"));
}

}  // namespace

}  // namespace scythe
