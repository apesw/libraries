return()
add_library(interface
    
)

target_include_directories(interface
    PUBLIC
        $(CMAKE_CURRENT_SOURCE_DIR)/include
)

# target_link_libraries(interface
#     PUBLIC
#         Qt6::Core
# )