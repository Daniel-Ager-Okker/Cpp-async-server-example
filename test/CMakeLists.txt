cmake_minimum_required(VERSION 3.23 FATAL_ERROR)

project(test-cpp-server C CXX)

set(CMAKE_CXX_STANDARD 20)

set(TCP_CLIENT_TARGET tcp-test-client)
add_executable(${TCP_CLIENT_TARGET} ${CMAKE_CURRENT_SOURCE_DIR}/tcp_client.cpp)
add_dependencies(${TCP_CLIENT_TARGET} cpp-server)

set(UDP_CLIENT_TARGET udp-test-client)
add_executable(${UDP_CLIENT_TARGET} ${CMAKE_CURRENT_SOURCE_DIR}/udp_client.cpp)
add_dependencies(${UDP_CLIENT_TARGET} cpp-server)

target_compile_options(${TCP_CLIENT_TARGET} PRIVATE
    -Wall
    -Wextra
    -fPIC

    -static-libstdc++
    -static-libgcc
)

set(SERVER ${CMAKE_BINARY_DIR}/src/cpp-server)
set(TEST_TCP_CLIENT ${CMAKE_BINARY_DIR}/test/tcp-test-client)
set(TEST_UDP_CLIENT ${CMAKE_BINARY_DIR}/test/udp-test-client)

add_test(
    NAME ${PROJECT_NAME}
    COMMAND bash -c "${CMAKE_CURRENT_SOURCE_DIR}/test.sh '${SERVER}' '${TEST_TCP_CLIENT}' '${TEST_UDP_CLIENT}'"
)