cmake_minimum_required(VERSION 3.16)

project(redis LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# compile_commands.json for clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(server src/server.cpp src/hashtable.cpp)
add_executable(client src/client.cpp)

target_include_directories(server PRIVATE include)
target_include_directories(client PRIVATE include)

# warnings
target_compile_options(server PRIVATE -Wall -Wextra)
target_compile_options(client PRIVATE -Wall -Wextra -Wpedantic)
