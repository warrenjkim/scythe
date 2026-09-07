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
        "@pulse//pulse/strings:cat",
    ],
)

cc_library(
    name = "arena",
    srcs = ["arena.cc"],
    hdrs = ["arena.h"],
    deps = [
        ":aligned_buffer",
        ":strand",
        "@pulse//pulse/core:stringify",
        "@pulse//pulse/strings:cat",
    ],
)

cc_test(
    name = "arena_test",
    srcs = ["arena_test.cc"],
    deps = [
        ":arena",
        ":strand",
        "@googletest//:gtest",
        "@googletest//:gtest_main",
        "@pulse//pulse/core:stringify",
        "@pulse//pulse/strings:cat",
    ],
)

cc_library(
    name = "bit_set",
    hdrs = ["bit_set.h"],
    deps = [
        "@pulse//pulse/core:stringify",
        "@pulse//pulse/strings:cat",
    ],
)

cc_test(
    name = "bit_set_test",
    srcs = ["bit_set_test.cc"],
    deps = [
        ":bit_set",
        "@googletest//:gtest",
        "@googletest//:gtest_main",
        "@pulse//pulse/core:stringify",
        "@pulse//pulse/strings:cat",
    ],
)

cc_library(
    name = "buffer_view",
    hdrs = ["buffer_view.h"],
    deps = [
        ":aligned_buffer",
        ":type_traits",
        "//scythe/schema:types",
        "@pulse//pulse/core:stringify",
        "@pulse//pulse/strings:cat",
    ],
)

cc_library(
    name = "ref_counted",
    hdrs = ["ref_counted.h"],
    deps = [
        "@pulse//pulse/core:demangle",
        "@pulse//pulse/core:stringify",
        "@pulse//pulse/strings:cat",
    ],
)

cc_library(
    name = "selection_vector",
    hdrs = ["selection_vector.h"],
    deps = [
        ":aligned_buffer",
        ":ref_counted",
        "@pulse//pulse/core:stringify",
        "@pulse//pulse/strings:cat",
    ],
)

cc_test(
    name = "selection_vector_test",
    srcs = ["selection_vector_test.cc"],
    deps = [
        ":aligned_buffer",
        ":selection_vector",
        "@googletest//:gtest",
        "@googletest//:gtest_main",
        "@pulse//pulse/core:stringify",
        "@pulse//pulse/strings:cat",
    ],
)

cc_library(
    name = "storage_args",
    hdrs = ["storage_args.h"],
    deps = [
        ":type_traits",
        ":validity_mask",
        "//scythe/schema:types",
    ],
)

cc_library(
    name = "strand",
    hdrs = ["strand.h"],
    deps = [
        "@pulse//pulse/core:stringify",
        "@pulse//pulse/strings:cat",
    ],
)

cc_test(
    name = "strand_test",
    srcs = ["strand_test.cc"],
    deps = [
        ":strand",
        "@googletest//:gtest",
        "@googletest//:gtest_main",
        "@pulse//pulse/core:stringify",
        "@pulse//pulse/strings:cat",
    ],
)

cc_library(
    name = "type_traits",
    hdrs = ["type_traits.h"],
    deps = [
        ":strand",
        "//scythe/schema:types",
        "@pulse//pulse/core:stringify",
        "@pulse//pulse/strings:cat",
    ],
)

cc_test(
    name = "type_traits_test",
    srcs = ["type_traits_test.cc"],
    deps = [
        ":strand",
        ":type_traits",
        "//scythe/schema:types",
        "@googletest//:gtest",
        "@googletest//:gtest_main",
        "@pulse//pulse/core:demangle",
        "@pulse//pulse/core:stringify",
        "@pulse//pulse/strings:cat",
    ],
)

cc_library(
    name = "validity_mask",
    hdrs = ["validity_mask.h"],
    deps = [
        ":bit_set",
        "@pulse//pulse/core:stringify",
        "@pulse//pulse/strings:cat",
    ],
)

cc_test(
    name = "validity_mask_test",
    srcs = ["validity_mask_test.cc"],
    deps = [
        ":validity_mask",
        "@googletest//:gtest",
        "@googletest//:gtest_main",
        "@pulse//pulse/core:stringify",
        "@pulse//pulse/strings:cat",
    ],
)

cc_library(
    name = "vector",
    hdrs = ["vector.h"],
    deps = [
        ":aligned_buffer",
        ":arena",
        ":buffer_view",
        ":ref_counted",
        ":storage_args",
        ":strand",
        ":type_traits",
        ":validity_mask",
        "//scythe/schema:types",
        "@pulse//pulse/core:stringify",
        "@pulse//pulse/strings:cat",
    ],
)

cc_test(
    name = "vector_test",
    srcs = ["vector_test.cc"],
    deps = [
        ":aligned_buffer",
        ":arena",
        ":ref_counted",
        ":strand",
        ":type_traits",
        ":vector",
        "//scythe/schema:types",
        "@googletest//:gtest",
        "@googletest//:gtest_main",
        "@pulse//pulse/core:stringify",
        "@pulse//pulse/strings:cat",
    ],
)
