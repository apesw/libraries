add_test(
    NAME test_utils
    COMMAND test_utils
)

add_executable(test_utils
    test_utils.cpp
)

target_link_libraries(test_utils
    PUBLIC
        GTest::gtest_main
        utils
)

set_property(GLOBAL APPEND PROPERTY TEST_EXECUTABLES test_utils)