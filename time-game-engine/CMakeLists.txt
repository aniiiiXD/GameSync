cmake_minimum_required(VERSION 3.15)
project(TimeGameEngine)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Enable threading
find_package(Threads REQUIRED)

# Add subdirectories
add_subdirectory(common)
add_subdirectory(server)
add_subdirectory(client-turnbased)
add_subdirectory(client-realtime)

# Print build information
message(STATUS "Building Time Game Engine")
message(STATUS "  - Server: time-game-server")
message(STATUS "  - Turn-based client: turnbased-client")
message(STATUS "  - Real-time client: realtime-client")
