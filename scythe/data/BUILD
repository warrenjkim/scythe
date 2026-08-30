package(default_visibility = ["//visibility:public"])

cc_library(
    name = "aligned_buffer",
    hdrs = ["aligned_buffer.h"],
    deps = [
        "@pulse//pulse/core:stringify",
        "@pulse//pulse/strings:cat",
    ],
)

cc_test(
    name = "aligned_buffer_test",
    srcs = ["aligned_buffer_test.cc"],
    deps = [
        ":aligned_buffer",
        "@googletest//:gtest",
        "@googletest//:gtest_main",
        "@pulse//pulse/core:stringify",
    ],
)

cc_library(
    name = "ref_counted",
    hdrs = ["ref_counted.h"],
)
