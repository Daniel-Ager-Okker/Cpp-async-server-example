cmake_minimum_required(VERSION 3.23 FATAL_ERROR)

project(cpp-server C CXX)

set(CMAKE_CXX_STANDARD 20)

add_executable(${PROJECT_NAME}
    ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/server.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/tcp_server.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/udp_server.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/util.cpp
)


# Public headers
target_sources(${PROJECT_NAME} PUBLIC
    FILE_SET cpp_server_HEADERS
    TYPE HEADERS
    BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/../include/
    FILES
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/server/server.h
)

target_compile_options(${PROJECT_NAME} PRIVATE
    -Wall
    -Wextra
    -fPIC

    -static-libstdc++
    -static-libgcc
)