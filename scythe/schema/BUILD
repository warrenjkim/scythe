load("@pulse//bazel:cc.bzl", "cc_library")

package(default_visibility = ["//visibility:public"])

cc_library(
    name = "logical_types",
    hdrs = ["logical_types.h"],
    deps = [
        "//scythe/data:physical_types",
        "@pulse//pulse/core:stringify",
        "@pulse//pulse/reflect:mirror",
    ],
)

cc_test(
    name = "logical_types_test",
    srcs = ["logical_types_test.cc"],
    deps = [
        ":logical_types",
        "//scythe/data:physical_types",
        "@googletest//:gtest",
        "@googletest//:gtest_main",
        "@pulse//pulse/core:stringify",
        "@pulse//pulse/core:type_list",
        "@pulse//pulse/strings:cat",
    ],
)
