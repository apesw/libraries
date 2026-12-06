add_library(neural_engine INTERFACE)

target_include_directories(neural_engine
    INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(neural_engine
    INTERFACE
        core
        models
        utils
)

if(BUILD_TESTING)
    add_subdirectory(test)
endif()
