add_library(core
    src/orchestrator.cpp
    src/paths.cpp
    src/process_manager.cpp
    src/gpu_manager.cpp
)

target_include_directories(core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../datacollector ${CMAKE_CURRENT_BINARY_DIR}/datacollector)

if(BUILD_TESTING)
    add_subdirectory(test)
endif()
