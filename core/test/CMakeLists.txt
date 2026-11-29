add_test(
    NAME test_core
    COMMAND test_core
)

add_executable(test_core
    test_core.cpp
)

target_link_libraries(test_core
    PUBLIC
        GTest::gtest_main
        core
)

set_property(GLOBAL APPEND PROPERTY TEST_EXECUTABLES test_core)