#include "scythe/kernel/dispatch.h"

#include <cstdint>
#include <cstring>
#include <functional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "pulse/core/stringify.h"
#include "scythe/data/aligned_buffer.h"
#include "scythe/data/kernel_args.h"
#include "scythe/data/physical_types.h"
#include "scythe/data/ref_counted.h"
#include "scythe/data/selection_vector.h"
#include "scythe/data/validity_mask.h"
#include "scythe/data/vector.h"
#include "scythe/kernel/select.h"
#include "scythe/schema/logical_types.h"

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

struct ReportType {
  template <PhysicalTag P>
  PhysicalType operator()(const KernelArgs<P>&) const {
    return P::kId;
  }
};

struct Inspect {
  template <typename Args>
  std::vector<std::string> operator()(const Args& args) const {
    std::vector<std::string> out;
    for (const auto& value : args.values) {
      out.push_back(pulse::ToString(value));
    }

    return out;
  }
};

template <typename T>
Vector MakeVector(LogicalType type, const std::vector<T>& values) {
  auto buffer = MakeRefCounted<AlignedBuffer>(values.size() * sizeof(T));
  std::memcpy(buffer->data(), values.data(), values.size() * sizeof(T));
  return Vector(type, std::move(buffer), ValidityMask(values.size()));
}

TEST(DispatchTest, ForwardsKernelReturnValue) {
  Vector vec = MakeVector<int32_t>(LogicalType::Integer(), {5, 12, 20});

  EXPECT_THAT(Dispatch(vec, CountRows{}), Eq(3));
}

TEST(DispatchTest, AcceptsKernelByLvalue) {
  Vector vec = MakeVector<int32_t>(LogicalType::Integer(), {5, 12, 20});

  CountRows kernel;

  EXPECT_THAT(Dispatch(vec, kernel), Eq(3));
}

TEST(DispatchTest, SelectsArgsForTheRuntimeType) {
  Vector integer = MakeVector<int32_t>(LogicalType::Integer(), {5, 12});
  Vector bigint = MakeVector<int64_t>(LogicalType::BigInt(), {5, 12});

  EXPECT_EQ(Dispatch(integer, ReportType{}), PhysicalType::kInt32);
  EXPECT_EQ(Dispatch(bigint, ReportType{}), PhysicalType::kInt64);
}

TEST(DispatchTest, ArgsExposeVectorContents) {
  Vector vec = MakeVector<int32_t>(LogicalType::Integer(), {5, 12, 20});

  EXPECT_THAT(Dispatch(vec, Inspect{}), ElementsAre("5", "12", "20"));
}

TEST(DispatchTest, BuildsATypedKernelPerRuntimeType) {
  Vector vec = MakeVector<int32_t>(LogicalType::Integer(), {5, 12, 20, 7, 30});
  SelectionVector selection_vector(vec.size());

  Dispatch(vec, [&]<PhysicalTag P>(const KernelArgs<P>& args) {
    if constexpr (std::is_arithmetic_v<typename P::CppType>) {
      SelectCompareConstant<P, std::less<>>{
          .rhs = static_cast<typename P::CppType>(10),
          .out = &selection_vector}(args);
    }
  });

  EXPECT_THAT(selection_vector.indices(), ElementsAre(0, 3));
}

}  // namespace

}  // namespace scythe
