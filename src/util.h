#ifndef STAT_H
#define STAT_H

// C++ includes
#include <cstdint>
#include <string>
#include <tuple>
#include <unordered_map>

struct epoll_event;
struct sockaddr_in;

//! Type for describe client event
struct ClientEvent {
    std::string addr;
    int         fd;

    enum class Protocol { TCP = 0, UDP };
    Protocol protocol;
};

/**
 * Get client address by it socket
 * @param client_socket_fd client socket file descriptor
 * @return success flag, address IPv4, port
 */
std::tuple<bool, std::string, uint16_t> get_client_addr(const int client_socket_fd);

/**
 * Get client address by it sockaddr_in
 * @param client_sockaddr_in client socket file descriptor
 * @return success flag, address IPv4, port
 */
std::tuple<bool, std::string, uint16_t> get_client_addr(const sockaddr_in& client_sockaddr_in);

#endif