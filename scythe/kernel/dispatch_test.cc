#include "scythe/kernel/dispatch.h"

#include <cstdint>
#include <cstring>
#include <functional>
#include <vector>

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "scythe/data/aligned_buffer.h"
#include "scythe/data/physical_types.h"
#include "scythe/data/ref_counted.h"
#include "scythe/data/selection_vector.h"
#include "scythe/data/vector.h"
#include "scythe/kernel/select.h"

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

template <PhysicalTag P>
Vector<P> MakeVector(const std::vector<typename P::CppType>& values) {
  using ValueType = typename P::CppType;
  auto buffer =
      MakeRefCounted<AlignedBuffer>(values.size() * sizeof(ValueType));
  std::memcpy(buffer->data(), values.data(), values.size() * sizeof(ValueType));
  return Vector<P>(std::move(buffer), values.size());
}

TEST(DispatchTest, SelectCompareConstant) {
  Vector<physical::Int32> vec = MakeVector<physical::Int32>({5, 12, 20, 7, 30});
  SelectionVector selection_vector(vec.size());

  Dispatch(vec, SelectCompareConstant<physical::Int32, std::less<>>{
                    .rhs = 10, .out = &selection_vector});

  EXPECT_THAT(selection_vector.indices(), ElementsAre(0, 3));
}

TEST(DispatchTest, ForwardsKernelReturnValue) {
  Vector<physical::Int32> vec = MakeVector<physical::Int32>({5, 12, 20});

  EXPECT_THAT(Dispatch(vec, CountRows{}), Eq(3));
}

TEST(DispatchTest, ArgsExposeVectorContents) {
  Vector<physical::Int32> vec = MakeVector<physical::Int32>({5, 12, 20});

  EXPECT_THAT(Dispatch(vec, Inspect{}), ElementsAre(5, 12, 20));
}

TEST(DispatchTest, AcceptsKernelByLvalue) {
  Vector<physical::Int32> vec = MakeVector<physical::Int32>({5, 12, 20, 7, 30});
  SelectionVector selection_vector(vec.size());

  SelectCompareConstant<physical::Int32, std::greater<>> kernel{
      .rhs = 10, .out = &selection_vector};
  Dispatch(vec, kernel);

  EXPECT_THAT(selection_vector.indices(), ElementsAre(1, 2, 4));
}

}  // namespace

}  // namespace scythe
