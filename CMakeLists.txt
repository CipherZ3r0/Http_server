cmake_minimum_required(VERSION 3.20)

project(http_server LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(http_server
    src/main.cpp
    src/server.cpp
    src/net/socket.cpp
    src/http/request.cpp
    src/http/response.cpp
)

target_include_directories(http_server PRIVATE
    ${PROJECT_SOURCE_DIR}/include
)