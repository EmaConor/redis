cmake_minimum_required(VERSION 3.16)

project(redis LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Genera compile_commands.json para clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(server server.cpp)
add_executable(client client.cpp)

# Opcional: warnings
target_compile_options(server PRIVATE -Wall -Wextra -Wpedantic)
target_compile_options(client PRIVATE -Wall -Wextra -Wpedantic)
