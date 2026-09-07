cc_library(
    name = "dispatch",
    hdrs = ["dispatch.h"],
    deps = [
        "//scythe/data:type_traits",
        "//scythe/data:vector",
        "//scythe/schema:types",
    ],
)

cc_test(
    name = "dispatch_test",
    srcs = ["dispatch_test.cc"],
    deps = [
        ":dispatch",
        ":select",
        "//scythe/data:aligned_buffer",
        "//scythe/data:ref_counted",
        "//scythe/data:selection_vector",
        "//scythe/data:storage_args",
        "//scythe/data:type_traits",
        "//scythe/data:vector",
        "//scythe/schema:types",
        "@googletest//:gtest",
        "@googletest//:gtest_main",
    ],
)

cc_library(
    name = "select",
    hdrs = ["select.h"],
    deps = [
        "//scythe/data:selection_vector",
        "//scythe/data:type_traits",
        "//scythe/schema:types",
        "@pulse//pulse/core:stringify",
        "@pulse//pulse/strings:cat",
    ],
)

cc_test(
    name = "select_test",
    srcs = ["select_test.cc"],
    deps = [
        ":select",
        "//scythe/data:selection_vector",
        "//scythe/data:storage_args",
        "//scythe/data:type_traits",
        "//scythe/data:validity_mask",
        "//scythe/schema:types",
        "@googletest//:gtest",
        "@googletest//:gtest_main",
        "@pulse//pulse/core:stringify",
        "@pulse//pulse/strings:cat",
    ],
)
