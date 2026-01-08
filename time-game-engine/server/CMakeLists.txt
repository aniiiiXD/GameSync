add_executable(time-game-server
    main.cpp
    server.cpp
    game_manager.cpp
    turn_based_game.cpp
    realtime_game.cpp
    connection_handler.cpp
)

target_link_libraries(time-game-server
    common
    Threads::Threads
)

target_include_directories(time-game-server PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
