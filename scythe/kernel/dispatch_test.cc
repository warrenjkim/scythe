#include "scythe/kernel/dispatch.h"

#include <cstddef>
#include <functional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "pulse/core/stringify.h"
#include "scythe/data/kernel_args.h"
#include "scythe/data/physical_types.h"
#include "scythe/data/selection_vector.h"
#include "scythe/data/vector.h"
#include "scythe/data/vector_builder.h"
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

TEST(DispatchTest, ForwardsKernelReturnValue) {
  Vector vec = *std::move(VectorBuilder(LogicalType::Integer())
                              .Append<physical::Int32>(5)
                              .Append<physical::Int32>(12)
                              .Append<physical::Int32>(20));

  EXPECT_THAT(Dispatch(vec, CountRows{}), Eq(3));
}

TEST(DispatchTest, AcceptsKernelByLvalue) {
  Vector vec = *std::move(VectorBuilder(LogicalType::Integer())
                              .Append<physical::Int32>(5)
                              .Append<physical::Int32>(12)
                              .Append<physical::Int32>(20));

  CountRows kernel;

  EXPECT_THAT(Dispatch(vec, kernel), Eq(3));
}

TEST(DispatchTest, SelectsArgsForTheRuntimeType) {
  Vector integer = *VectorBuilder(LogicalType::Integer());
  Vector bigint = *VectorBuilder(LogicalType::BigInt());

  EXPECT_THAT(Dispatch(integer, ReportType{}), Eq(PhysicalType::kInt32));
  EXPECT_THAT(Dispatch(bigint, ReportType{}), Eq(PhysicalType::kInt64));
}

TEST(DispatchTest, ArgsExposeVectorContents) {
  Vector vec = *std::move(VectorBuilder(LogicalType::Integer())
                              .Append<physical::Int32>(5)
                              .Append<physical::Int32>(12)
                              .Append<physical::Int32>(20));

  EXPECT_THAT(Dispatch(vec, Inspect{}), ElementsAre("5", "12", "20"));
}

TEST(DispatchTest, BuildsATypedKernelPerRuntimeType) {
  Vector vec = *std::move(VectorBuilder(LogicalType::Integer())
                              .Append<physical::Int32>(5)
                              .Append<physical::Int32>(12)
                              .Append<physical::Int32>(20)
                              .Append<physical::Int32>(7)
                              .Append<physical::Int32>(30));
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
