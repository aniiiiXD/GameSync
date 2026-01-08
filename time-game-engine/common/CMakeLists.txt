add_library(common STATIC
    protocol.cpp
    time_utils.cpp
)

target_include_directories(common PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
