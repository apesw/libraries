add_test(
    NAME test_datacollector
    COMMAND test_datacollector
)

add_executable(test_datacollector
    test_datacollector.cpp
)

target_link_libraries(test_datacollector
    PUBLIC
        GTest::gtest_main
        datacollector
)

set_property(GLOBAL APPEND PROPERTY TEST_EXECUTABLES test_datacollector)