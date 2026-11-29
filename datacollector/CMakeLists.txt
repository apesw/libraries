add_library(datacollector
    src/data_collector.cpp
    src/data_processor.cpp
    src/crawler_engine.cpp
    src/data_validator.cpp
)

target_include_directories(datacollector
    PUBLIC
        $(CMAKE_CURRENT_SOURCE_DIR)/include
)

target_link_libraries(datacollector
    PUBLIC
        core
)

add_subdirectory(test)