package(default_visibility = ["//visibility:public"])

cc_library(
    name = "types",
    hdrs = ["types.h"],
    deps = [
        "@pulse//pulse/core:stringify",
        "@pulse//pulse/strings:cat",
    ],
)

cc_library(
    name = "string_view",
    hdrs = ["string_view.h"],
)

cc_library(
    name = "type_traits",
    hdrs = ["type_traits.h"],
    deps = [
        ":string_view",
        ":types",
    ],
)

cc_test(
    name = "type_traits_test",
    srcs = ["type_traits_test.cc"],
    deps = [
        ":string_view",
        ":type_traits",
        ":types",
        "@googletest//:gtest",
        "@googletest//:gtest_main",
    ],
)
