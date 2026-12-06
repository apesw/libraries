add_executable(test_neural_engine
    test_neural_engine.cpp
)

target_link_libraries(test_neural_engine
    PRIVATE
        GTest::gtest_main
        neural_engine
)

add_test(NAME test_neural_engine COMMAND test_neural_engine)
set_property(GLOBAL APPEND PROPERTY TEST_EXECUTABLES test_neural_engine)
