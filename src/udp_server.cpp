// relative includes
#include "udp_server.h"
#include "tcp_server.h"
#include "util.h"

// GNU C library incldues
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <syslog.h>
#include <unistd.h>

// C++ inlcudes
#include <chrono>
#include <cstring>
#include <format>
#include <iostream>
#include <mutex>
#include <regex>
#include <sstream>
#include <unordered_set>

// lib includes
#include <server/server.h>

struct UdpStorage {
    std::mutex                      mtx;
    std::unordered_set<std::string> clients; // ever connected clients
};
static UdpStorage STORAGE;

//! Handle UDP client message
static bool __udp_handle_msg(const char* msg, const int sock_fd, sockaddr_in* peer_addr);

//! Create configurated UDP socket
int udp_create_socket(const int port, const int epoll_fd) {
    // 1.Socket file descriptor
    const int sock_fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock_fd < 0) {
        syslog(LOG_ERR, "Can't create UDP socket\n");
        syslog(LOG_ERR, "Error: %s\n\n", strerror(errno));
        return -1;
    }

    const int sock_fd_flags = fcntl(sock_fd, F_GETFL, 0);
    if (sock_fd_flags < 0) {
        syslog(LOG_ERR, "[UDP] Error while getting server fd flags: %s\n", strerror(errno));
        close(sock_fd);
        return -1;
    }
    if (fcntl(sock_fd, F_SETFL, sock_fd_flags | O_NONBLOCK) < 0) {
        syslog(LOG_ERR,
               "[UDP] Error while making client server fd non blocking: %s\n",
               strerror(errno));

        close(sock_fd);
        return -1;
    }

    // 2.Options
    int opt = 1;
    if (setsockopt(sock_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
        syslog(LOG_ERR, "[UDP] Can't set server options\n");
        syslog(LOG_ERR, "Error: %s\n\n", strerror(errno));
        return false;
    }

    // 3.Server data
    sockaddr_in server_addr;

    server_addr.sin_family = AF_INET;
    server_addr.sin_port   = htons(port);
    inet_pton(AF_INET, "0.0.0.0", &server_addr.sin_addr);

    // 4.Binding
    const int bind_ret = bind(sock_fd, (const sockaddr*)&server_addr, sizeof(server_addr));
    if (bind_ret < 0) {
        syslog(LOG_ERR, "[UDP] Can't bind socket fd to server addr object\n");
        syslog(LOG_ERR, "Error: %s\n\n", strerror(errno));
        return -1;
    }

    // 5.Epoll registration logic
    epoll_event ev;
    ev.events  = EPOLLIN | EPOLLET;
    ev.data.fd = sock_fd;

    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, sock_fd, &ev) == -1) {
        syslog(LOG_ERR, "Error while socket configuration: %s\n", strerror(errno));
        return -1;
    }

    return sock_fd;
}

//! Handle new UDP client connection
void udp_handle_conn(const epoll_event& ev) {
    while (true) {
        // 1.Read data
        sockaddr_in peer_addr;
        socklen_t   peer_addr_len;

        char buffer[1024];
        int  bytes_cnt =
            recvfrom(ev.data.fd, buffer, sizeof(buffer), 0, (sockaddr*)&peer_addr, &peer_addr_len);

        if (bytes_cnt <= 0) {
            break;
        } else {
            const auto [ok, client_addr, client_port] = get_client_addr(peer_addr);
            if (!ok) {
                syslog(LOG_ERR, "[UDP] Error while getting client IPv4, fd is %d\n\n", ev.data.fd);
                continue;
            } else {
                syslog(LOG_INFO,
                       "[UDP] Got data from client %s, client port is %d\n\n",
                       client_addr.c_str(),
                       client_port);

                std::unique_lock<std::mutex> lock(STORAGE.mtx);
                STORAGE.clients.insert(client_addr);
            }

            if (!__udp_handle_msg(buffer, ev.data.fd, &peer_addr)) {
                syslog(LOG_ERR, "[UDP] Can't send data to %s\n", client_addr.c_str());
                syslog(LOG_ERR, "[UDP] Error is '%s'\n\n", strerror(errno));
            }
        }
    }
}

//! Get info about clients
int udp_get_clients_cnt() {
    std::unique_lock lock(STORAGE.mtx);
    return STORAGE.clients.size();
}

bool __udp_handle_msg(const char* msg, const int sock_fd, sockaddr_in* peer_addr) {
    auto send_fn = [&](const std::string& resp) -> bool {
        ssize_t bytes_cnt = sendto(
            sock_fd, resp.c_str(), resp.length(), 0, (sockaddr*)peer_addr, sizeof(*peer_addr));

        return bytes_cnt > 0;
    };

    // 1.Parse HTTP-message (we will work with start row only)
    std::istringstream stream(msg);
    std::string        start_line;

    std::getline(stream, start_line);
    if (start_line.back() == '\r') {
        start_line.back() = '\0';
    }

    std::string resposne = "";

    // 2.Validate and handle
    bool shutdown = false;

    std::regex pattern(R"(^GET\s+(\S+)\s+HTTP\/.*)");

    std::smatch match;
    if (!std::regex_match(start_line, match, pattern)) {
        resposne = "invalid request (does not comply with the HTTP specification)";
    } else {
        const std::string cmd = match[1];

        if (cmd.front() != '/') {
            resposne = cmd;
        }

        if (cmd == "/time") {
            auto now     = std::chrono::system_clock::now();
            auto now_sec = std::chrono::floor<std::chrono::seconds>(now);
            resposne     = std::format("{:%Y-%m-%d %H:%M:%S}", now_sec);
        } else if (cmd == "/stats") {
            const auto [total, connected] = tcp_get_clients_cnt();
            const int udp_total           = udp_get_clients_cnt();

            resposne = std::format("total connected TCP clients count is {}, now connected count "
                                   "is {}; total connected UDP clients is {}",
                                   total,
                                   connected,
                                   udp_total);
        } else if (cmd == "/shutdown") {
            resposne = "inited shutdown operation";
            shutdown = true;
        } else {
            resposne = cmd;
        }
    }
    resposne += '\n';

    bool sent = send_fn(resposne);

    if (shutdown) {
        stop_server();
    }

    return sent;
}
