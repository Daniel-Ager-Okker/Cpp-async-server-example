// relative includes
#include "util.h"

// GNU C library includes
#include <arpa/inet.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <unistd.h>

// C++ includes
#include <chrono>
#include <cstring>
#include <iostream>

//! Get client address by it socket
std::tuple<bool, std::string, uint16_t> get_client_addr(const int client_socket_fd) {
    sockaddr_in client_address;
    socklen_t   addr_len = sizeof(client_address);

    if (getpeername(client_socket_fd, (sockaddr*)&client_address, &addr_len) == 0) {
        char client_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &(client_address.sin_addr), client_ip, INET_ADDRSTRLEN);

        const uint16_t port = ntohs(client_address.sin_port);

        return {true, client_ip, port};
    } else {
        return {false, "", -1};
    }
}

//! Get client address by it sockaddr_in
std::tuple<bool, std::string, uint16_t> get_client_addr(const sockaddr_in& client_sockaddr_in) {
    char client_ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &client_sockaddr_in.sin_addr, client_ip, sizeof(client_ip));

    uint16_t port = ntohs(client_sockaddr_in.sin_port);

    return {true, client_ip, port};
}
