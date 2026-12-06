target_sources(core PRIVATE
    src/data_collector.cpp
    src/data_processor.cpp
    src/crawler_engine.cpp
    src/data_validator.cpp
)

target_include_directories(core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

add_library(datacollector INTERFACE)
target_link_libraries(datacollector INTERFACE core)

if(BUILD_TESTING)
    add_subdirectory(test)
endif()