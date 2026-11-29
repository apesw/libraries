return()
# Still a qt version. Need to build a general executor
add_library(models
    src/byte_model.cpp
    
)

target_include_directories(models
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

