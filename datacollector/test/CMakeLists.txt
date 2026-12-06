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

find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_test(
    NAME test_python_crawler
    COMMAND ${Python3_EXECUTABLE} -m unittest discover -s ${CMAKE_CURRENT_SOURCE_DIR} -p test_crawler.py
)
set_tests_properties(test_python_crawler PROPERTIES
    ENVIRONMENT "PYTHONDONTWRITEBYTECODE=1"
)