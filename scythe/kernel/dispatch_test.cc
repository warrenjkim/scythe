#include "scythe/kernel/dispatch.h"

#include <cstdint>
#include <cstring>
#include <functional>
#include <vector>

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "scythe/data/aligned_buffer.h"
#include "scythe/data/ref_counted.h"
#include "scythe/data/selection_vector.h"
#include "scythe/data/type_traits.h"
#include "scythe/data/vector.h"
#include "scythe/kernel/select.h"
#include "scythe/schema/types.h"

namespace scythe {

namespace {

using ::testing::ElementsAre;
using ::testing::Eq;

struct CountRows {
  template <typename Args>
  size_t operator()(const Args& args) const {
    return args.values.size();
  }
};

struct Inspect {
  template <typename Args>
  std::vector<int32_t> operator()(const Args& args) const {
    return {args.values.begin(), args.values.end()};
  }
};

template <PhysicalType P>
Vector<P> MakeVector(
    const std::vector<typename PhysicalTypeTraits<P>::CppType>& values) {
  using ValueType = typename PhysicalTypeTraits<P>::CppType;
  auto buffer =
      MakeRefCounted<AlignedBuffer>(values.size() * sizeof(ValueType));
  std::memcpy(buffer->data(), values.data(), values.size() * sizeof(ValueType));
  return Vector<P>(std::move(buffer), values.size());
}

TEST(DispatchTest, SelectCompareConstant) {
  Vector<PhysicalType::kInt32> vec =
      MakeVector<PhysicalType::kInt32>({5, 12, 20, 7, 30});
  SelectionVector selection_vector(vec.size());

  Dispatch(vec, SelectCompareConstant<PhysicalType::kInt32, std::less<>>{
                    .rhs = 10, .out = &selection_vector});

  EXPECT_THAT(selection_vector.indices(), ElementsAre(0, 3));
}

TEST(DispatchTest, ForwardsKernelReturnValue) {
  Vector<PhysicalType::kInt32> vec =
      MakeVector<PhysicalType::kInt32>({5, 12, 20});

  EXPECT_THAT(Dispatch(vec, CountRows{}), Eq(3));
}

TEST(DispatchTest, ArgsExposeVectorContents) {
  Vector<PhysicalType::kInt32> vec =
      MakeVector<PhysicalType::kInt32>({5, 12, 20});

  EXPECT_THAT(Dispatch(vec, Inspect{}), ElementsAre(5, 12, 20));
}

TEST(DispatchTest, AcceptsKernelByLvalue) {
  Vector<PhysicalType::kInt32> vec =
      MakeVector<PhysicalType::kInt32>({5, 12, 20, 7, 30});
  SelectionVector selection_vector(vec.size());

  SelectCompareConstant<PhysicalType::kInt32, std::greater<>> kernel{
      .rhs = 10, .out = &selection_vector};
  Dispatch(vec, kernel);

  EXPECT_THAT(selection_vector.indices(), ElementsAre(1, 2, 4));
}

}  // namespace

}  // namespace scythe
