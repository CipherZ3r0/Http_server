cmake_minimum_required(VERSION 3.20)

project("http_server" CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON )
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable("http_server" main.cpp)