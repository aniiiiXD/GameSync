add_executable(realtime-client
    main.cpp
    client.cpp
)

target_link_libraries(realtime-client
    common
    Threads::Threads
)

target_include_directories(realtime-client PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
