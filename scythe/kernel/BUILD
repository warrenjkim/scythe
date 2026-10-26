cc_library(
    name = "dispatch",
    hdrs = ["dispatch.h"],
    deps = [
        "//scythe/data:physical_types",
        "//scythe/data:vector",
    ],
)

cc_test(
    name = "dispatch_test",
    srcs = ["dispatch_test.cc"],
    deps = [
        ":dispatch",
        ":select",
        "//scythe/data:aligned_buffer",
        "//scythe/data:kernel_args",
        "//scythe/data:physical_types",
        "//scythe/data:ref_counted",
        "//scythe/data:selection_vector",
        "//scythe/data:validity_mask",
        "//scythe/data:vector",
        "//scythe/schema:logical_types",
        "@googletest//:gtest",
        "@googletest//:gtest_main",
        "@pulse//pulse/core:stringify",
    ],
)

cc_library(
    name = "select",
    hdrs = ["select.h"],
    deps = [
        "//scythe/data:physical_types",
        "//scythe/data:selection_vector",
        "@pulse//pulse/core:stringify",
        "@pulse//pulse/strings:cat",
    ],
)

cc_test(
    name = "select_test",
    srcs = ["select_test.cc"],
    deps = [
        ":select",
        "//scythe/data:kernel_args",
        "//scythe/data:physical_types",
        "//scythe/data:selection_vector",
        "//scythe/data:validity_mask",
        "@googletest//:gtest",
        "@googletest//:gtest_main",
        "@pulse//pulse/core:stringify",
        "@pulse//pulse/strings:cat",
    ],
)
