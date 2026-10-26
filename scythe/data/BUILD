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
        ":physical_types",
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
    name = "kernel_args",
    hdrs = ["kernel_args.h"],
    deps = [
        ":physical_types",
        ":validity_mask",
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
    name = "physical_types",
    hdrs = ["physical_types.h"],
    deps = [
        ":strand",
        "@pulse//pulse/core:stringify",
        "@pulse//pulse/core:type_list",
    ],
)

cc_test(
    name = "physical_types_test",
    srcs = ["physical_types_test.cc"],
    deps = [
        ":physical_types",
        ":strand",
        "@googletest//:gtest",
        "@googletest//:gtest_main",
        "@pulse//pulse/core:stringify",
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
        ":kernel_args",
        ":physical_types",
        ":ref_counted",
        ":strand",
        ":validity_mask",
        "//scythe/schema:logical_types",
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
        ":kernel_args",
        ":physical_types",
        ":ref_counted",
        ":strand",
        ":validity_mask",
        ":vector",
        "//scythe/schema:logical_types",
        "@googletest//:gtest",
        "@googletest//:gtest_main",
        "@pulse//pulse/core:stringify",
        "@pulse//pulse/strings:cat",
    ],
)

cc_library(
    name = "vector_builder",
    hdrs = ["vector_builder.h"],
    deps = [
        ":aligned_buffer",
        ":arena",
        ":physical_types",
        ":ref_counted",
        ":strand",
        ":validity_mask",
        ":vector",
        "//scythe/schema:logical_types",
    ],
)

cc_test(
    name = "vector_builder_test",
    srcs = ["vector_builder_test.cc"],
    deps = [
        ":physical_types",
        ":vector",
        ":vector_builder",
        "//scythe/schema:logical_types",
        "@googletest//:gtest",
        "@googletest//:gtest_main",
    ],
)
