#include "scythe/kernel/select.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "pulse/core/stringify.h"
#include "pulse/strings/cat.h"
#include "scythe/data/selection_vector.h"
#include "scythe/data/storage_args.h"
#include "scythe/data/type_traits.h"
#include "scythe/data/validity_mask.h"
#include "scythe/schema/types.h"

namespace scythe {

namespace {

using ::testing::ElementsAre;
using ::testing::ElementsAreArray;
using ::testing::Eq;
using ::testing::MatchesRegex;
using ::testing::TestParamInfo;
using ::testing::TestWithParam;
using ::testing::ValuesIn;

inline constexpr std::string_view kAddress = R"re(0x[0-9a-f]+)re";

struct AlwaysTrue {
  template <typename A, typename B>
  bool operator()(const A&, const B&) const {
    return true;
  }
};

struct IsEven {
  bool operator()(int32_t v, int32_t) const { return v % 2 == 0; }
};

struct IsPositive {
  bool operator()(int32_t v) const { return v > 0; }
};

// TODO(move to util file)
template <PhysicalType P>
class TestInput {
 public:
  using ValueType = typename PhysicalTypeTraits<P>::CppType;

  explicit TestInput(std::vector<ValueType> values)
      : values_(std::move(values)), mask_(values_.size()) {}

  size_t size() const { return values_.size(); }

  ValidityMask& mask() { return mask_; }

  internal::FlatStorageArgs<P> args() const {
    return {.values = std::span<const ValueType>(values_), .mask = mask_};
  }

 private:
  std::vector<ValueType> values_;
  ValidityMask mask_;
};

struct LessThanCase {
  std::string name;
  std::vector<int32_t> values;
  int32_t rhs;
  std::vector<uint32_t> expected;
};

class SelectLessThanTest : public TestWithParam<LessThanCase> {};

TEST_P(SelectLessThanTest, SelectsMatchingRows) {
  TestInput<PhysicalType::kInt32> input(GetParam().values);
  SelectionVector selection_vector(input.size());

  SelectCompareConstant<PhysicalType::kInt32, std::less<>>{
      .rhs = GetParam().rhs, .out = &selection_vector}(input.args());

  EXPECT_THAT(selection_vector.indices(),
              ElementsAreArray(GetParam().expected));
  EXPECT_THAT(selection_vector.count(), Eq(GetParam().expected.size()));
}

INSTANTIATE_TEST_SUITE_P(
    SelectCompareConstantTest, SelectLessThanTest,
    ValuesIn<LessThanCase>({
        {.name = "SomeMatch",
         .values = {5, 12, 20, 7, 30},
         .rhs = 10,
         .expected = {0, 3}},
        {.name = "NoneMatch", .values = {5, 12, 20}, .rhs = 0, .expected = {}},
        {.name = "AllMatch",
         .values = {5, 12, 20},
         .rhs = 100,
         .expected = {0, 1, 2}},
        {.name = "TrailingNonMatch",
         .values = {5, 30},
         .rhs = 10,
         .expected = {0}},
        {.name = "EmptyInput", .values = {}, .rhs = 10, .expected = {}},
    }),
    [](const TestParamInfo<LessThanCase>& info) { return info.param.name; });

TEST(SelectCompareConstantTest, EqualToSelectsDuplicates) {
  TestInput<PhysicalType::kInt32> input({7, 3, 7, 1, 7});
  SelectionVector selection_vector(input.size());

  SelectCompareConstant<PhysicalType::kInt32, std::equal_to<>>{
      .rhs = 7, .out = &selection_vector}(input.args());

  EXPECT_THAT(selection_vector.indices(), ElementsAre(0, 2, 4));
}

TEST(SelectCompareConstantTest, ConstantPredicateSelectsEveryRow) {
  TestInput<PhysicalType::kInt32> input({5, 12, 20, 7, 30});
  SelectionVector selection_vector(input.size());

  SelectCompareConstant<PhysicalType::kInt32, AlwaysTrue>{
      .rhs = 0, .out = &selection_vector}(input.args());

  EXPECT_THAT(selection_vector.indices(), ElementsAre(0, 1, 2, 3, 4));
}

TEST(SelectCompareConstantTest, PredicateIgnoringRhsSelectsEvenValues) {
  TestInput<PhysicalType::kInt32> input({5, 12, 20, 7, 30});
  SelectionVector selection_vector(input.size());

  SelectCompareConstant<PhysicalType::kInt32, IsEven>{
      .rhs = 0, .out = &selection_vector}(input.args());

  EXPECT_THAT(selection_vector.indices(), ElementsAre(1, 2, 4));
}

TEST(SelectCompareConstantTest, ReusesSelectionVectorAcrossCalls) {
  TestInput<PhysicalType::kInt32> input({5, 12, 20, 7, 30});
  SelectionVector selection_vector(input.size());

  SelectCompareConstant<PhysicalType::kInt32, std::less<>>{
      .rhs = 10, .out = &selection_vector}(input.args());
  ASSERT_THAT(selection_vector.indices(), ElementsAre(0, 3));

  SelectCompareConstant<PhysicalType::kInt32, std::greater<>>{
      .rhs = 25, .out = &selection_vector}(input.args());
  EXPECT_THAT(selection_vector.indices(), ElementsAre(4));
}

TEST(SelectCompareConstantTest, WorksOnInt64) {
  TestInput<PhysicalType::kInt64> input({1'000, 5'000'000'000, 42});
  SelectionVector selection_vector(input.size());

  SelectCompareConstant<PhysicalType::kInt64, std::greater<>>{
      .rhs = 1'000'000, .out = &selection_vector}(input.args());

  EXPECT_THAT(selection_vector.indices(), ElementsAre(1));
}

TEST(SelectCompareConstantTest, NullRowFailsPredicateEvenWhenValueMatches) {
  TestInput<PhysicalType::kInt32> input({5, 12, 7, 30});
  input.mask().SetNull(2);  // 7 would otherwise match
  SelectionVector selection_vector(input.size());

  SelectCompareConstant<PhysicalType::kInt32, std::less<>>{
      .rhs = 10, .out = &selection_vector}(input.args());

  EXPECT_THAT(selection_vector.indices(), ElementsAre(0));
}

TEST(SelectCompareConstantTest, NullOnNonMatchingRowChangesNothing) {
  TestInput<PhysicalType::kInt32> input({5, 12, 7, 30});
  input.mask().SetNull(1);  // 12 already fails
  SelectionVector selection_vector(input.size());

  SelectCompareConstant<PhysicalType::kInt32, std::less<>>{
      .rhs = 10, .out = &selection_vector}(input.args());

  EXPECT_THAT(selection_vector.indices(), ElementsAre(0, 2));
}

TEST(SelectCompareConstantTest, AllNullSelectsNothing) {
  TestInput<PhysicalType::kInt32> input({5, 7, 3});
  input.mask().SetAllNull();
  SelectionVector selection_vector(input.size());

  SelectCompareConstant<PhysicalType::kInt32, std::less<>>{
      .rhs = 10, .out = &selection_vector}(input.args());

  EXPECT_THAT(selection_vector.count(), Eq(0));
}

TEST(SelectWhereTest, UnaryPredicateSelectsMatchingRows) {
  TestInput<PhysicalType::kInt32> input({-3, 5, 0, 12, -1});
  SelectionVector selection_vector(input.size());

  SelectPredicate<PhysicalType::kInt32, IsPositive>{.out = &selection_vector}(
      input.args());

  EXPECT_THAT(selection_vector.indices(), ElementsAre(1, 3));
}

TEST(SelectWhereTest, NullRowFailsPredicate) {
  TestInput<PhysicalType::kInt32> input({-3, 5, 0, 12, -1});
  input.mask().SetNull(3);
  SelectionVector selection_vector(input.size());

  SelectPredicate<PhysicalType::kInt32, IsPositive>{.out = &selection_vector}(
      input.args());

  EXPECT_THAT(selection_vector.indices(), ElementsAre(1));
}

TEST(SelectCompareVectorsTest, ComparesRows) {
  TestInput<PhysicalType::kInt32> input({5, 12, 20, 7});
  TestInput<PhysicalType::kInt32> rhs({10, 10, 5, 100});
  SelectionVector selection_vector(input.size());

  SelectCompareVectors<PhysicalType::kInt32, std::less<>>{
      .rhs = rhs.args().values,
      .rhs_mask = rhs.mask(),
      .out = &selection_vector}(input.args());

  EXPECT_THAT(selection_vector.indices(), ElementsAre(0, 3));
}

TEST(SelectCompareVectorsTest, NullLeftRowFailsPredicate) {
  TestInput<PhysicalType::kInt32> input({5, 12, 20, 7});
  input.mask().SetNull(0);
  TestInput<PhysicalType::kInt32> rhs({10, 10, 5, 100});
  SelectionVector selection_vector(input.size());

  SelectCompareVectors<PhysicalType::kInt32, std::less<>>{
      .rhs = rhs.args().values,
      .rhs_mask = rhs.mask(),
      .out = &selection_vector}(input.args());

  EXPECT_THAT(selection_vector.indices(), ElementsAre(3));
}

TEST(SelectCompareVectorsTest, NullRightRowFailsPredicate) {
  TestInput<PhysicalType::kInt32> input({5, 12, 20, 7});
  TestInput<PhysicalType::kInt32> rhs({10, 10, 5, 100});
  rhs.mask().SetNull(0);  // 5 < 10 would otherwise match
  SelectionVector selection_vector(input.size());

  SelectCompareVectors<PhysicalType::kInt32, std::less<>>{
      .rhs = rhs.args().values,
      .rhs_mask = rhs.mask(),
      .out = &selection_vector}(input.args());

  EXPECT_THAT(selection_vector.indices(), ElementsAre(3));
}

TEST(SelectCompareVectorsTest, NullOnBothSidesOfDifferentRows) {
  TestInput<PhysicalType::kInt32> input({5, 12, 20, 7});
  input.mask().SetNull(0);
  TestInput<PhysicalType::kInt32> rhs({10, 10, 5, 100});
  rhs.mask().SetNull(3);
  SelectionVector selection_vector(input.size());

  SelectCompareVectors<PhysicalType::kInt32, std::less<>>{
      .rhs = rhs.args().values,
      .rhs_mask = rhs.mask(),
      .out = &selection_vector}(input.args());

  EXPECT_THAT(selection_vector.count(), Eq(0));
}

TEST(SelectPredicateTest, Stringify) {
  SelectionVector selection_vector(4);

  const SelectPredicate<PhysicalType::kInt32, IsPositive> kernel{
      .out = &selection_vector};

  EXPECT_THAT(
      pulse::ToString(kernel),
      MatchesRegex(pulse::strings::Cat(
          R"re(scythe::SelectPredicate<scythe::PhysicalType::kInt32,)re",
          R"re(scythe::\(anonymous namespace\)::IsPositive>)re",
          R"re(\{\.out=)re", kAddress, R"re(\})re")));
}

TEST(SelectCompareConstantTest, Stringify) {
  SelectionVector selection_vector(4);

  const SelectCompareConstant<PhysicalType::kInt32, std::less<>> kernel{
      .rhs = 10, .out = &selection_vector};

  EXPECT_THAT(
      pulse::ToString(kernel),
      MatchesRegex(pulse::strings::Cat(
          R"re(scythe::SelectCompareConstant<scythe::PhysicalType::kInt32,)re",
          R"re(std::less<void>>\{\.rhs=10,\.out=)re", kAddress, R"re(\})re")));
}

TEST(SelectCompareVectorsTest, Stringify) {
  SelectionVector selection_vector(4);
  TestInput<PhysicalType::kInt64> rhs({10, 20, 30});

  const SelectCompareVectors<PhysicalType::kInt64, std::less<>> kernel{
      .rhs = rhs.args().values,
      .rhs_mask = rhs.mask(),
      .out = &selection_vector};

  EXPECT_THAT(
      pulse::ToString(kernel),
      MatchesRegex(pulse::strings::Cat(
          R"re(scythe::SelectCompareVectors<scythe::PhysicalType::kInt64,)re",
          R"re(std::less<void>>\{\.rhs=)re", kAddress, R"re(,\.rhs_size=3)re",
          R"re(,\.rhs_mask=scythe::ValidityMask{.validity_=scythe::BitSet{.size_=3,.bits_=111}})re",
          R"re(,\.out=)re", kAddress, R"re(\})re")));
}

}  // namespace

}  // namespace scythe
