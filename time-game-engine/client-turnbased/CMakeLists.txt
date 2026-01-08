add_executable(turnbased-client
    main.cpp
    client.cpp
)

target_link_libraries(turnbased-client
    common
    Threads::Threads
)

target_include_directories(turnbased-client PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
