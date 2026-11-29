cmake_minimum_required(VERSION 4.1)

project (LINK_LIBRARIES
    VERSION 0.0.1
    LANGUAGES CXX
)

include(CTest)


find_package(GTest REQUIRED)


# Libraries
add_subdirectory(interfaces)


# Four major parts
# Loading models
add_subdirectory(models)

# Core
# Main communication library
# Execute request
# This requires some work on implementing GPU, CPU and NPU workload detection
# The functionality should give expectations
add_subdirectory(core)

# dataCollector
# Requires core
add_subdirectory(datacollector)

# Trainer
# The training part should be using script_execution
# which is not developed yet. (The idea is to be able to run a prepared script or executable
# in a controlled manner. The process should be able to be stopped if necessary)
add_subdirectory(training)


# Additional functionality
# for commonly used functionality
#add_subdirectory(common)

# Utilities
add_subdirectory(utils)

if(BUILD_TESTING)
    get_property(TEST_EXECUTABLES GLOBAL PROPERTY TEST_EXECUTABLES)

    add_custom_target(run_tests ALL
        COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure
        WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
        COMMENT "Running tests")

    if(TEST_EXECUTABLES)
        add_dependencies(run_tests ${TEST_EXECUTABLES})
    endif()
endif()