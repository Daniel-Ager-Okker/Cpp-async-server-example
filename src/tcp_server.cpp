// relative includes
#include "tcp_server.h"
#include "udp_server.h"
#include "util.h"

// GNU C library includes
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <syslog.h>
#include <unistd.h>

// C++ includes
#include <algorithm>
#include <atomic>
#include <cassert>
#include <chrono>
#include <cstring>
#include <format>
#include <iostream>
#include <mutex>
#include <regex>
#include <sstream>
#include <vector>

// lib cinludes
#include <server/server.h>

struct TcpStorage {
    std::mutex                            mtx;
    std::unordered_map<std::string, bool> clients; // addr --> connected flag
};
static TcpStorage STORAGE;

//! Handle TCP client message
static void __tcp_handle_msg(const ClientEvent* cl_ev, const char* msg);

//! Create configurated TCP socket
int tcp_create_socket(const int port, const int epoll_fd) {
    // 1.Socket file descriptor
    const int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd < 0) {
        syslog(LOG_ERR, "[TCP] Can't create TCP socket\n");
        syslog(LOG_ERR, "[TCP] Error: %s\n\n", strerror(errno));
        return -1;
    }

    const int sock_fd_flags = fcntl(sock_fd, F_GETFL, 0);
    if (sock_fd_flags < 0) {
        syslog(LOG_ERR, "[TCP] Error while getting server fd flags: %s\n", strerror(errno));
        close(sock_fd);
        return -1;
    }
    if (fcntl(sock_fd, F_SETFL, sock_fd_flags | O_NONBLOCK) < 0) {
        syslog(LOG_ERR,
               "[TCP] Error while making client server fd non blocking: %s\n",
               strerror(errno));

        close(sock_fd);
        return -1;
    }

    // 2.Options
    int opt = 1;
    if (setsockopt(sock_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
        syslog(LOG_ERR, "[TCP] Can't set server options\n");
        syslog(LOG_ERR, "[TCP] Error: %s\n\n", strerror(errno));
        return false;
    }

    // 3.Server data
    sockaddr_in server_addr;

    server_addr.sin_family      = AF_INET;
    server_addr.sin_port        = htons(port);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    // 4.Binding
    const int bind_ret = bind(sock_fd, (const sockaddr*)&server_addr, sizeof(server_addr));
    if (bind_ret < 0) {
        syslog(LOG_ERR, "[TCP] Can't bind socket fd to server addr object\n");
        syslog(LOG_ERR, "[TCP] Error: %s\n\n", strerror(errno));
        return -1;
    }

    // 5.Listening
    if (listen(sock_fd, SOMAXCONN) == -1) {
        syslog(LOG_ERR, "[TCP] Can't listen fd\n");
        syslog(LOG_ERR, "[TCP] Error: %s\n\n", strerror(errno));
        return -1;
    }

    // 6.Epoll registration logic
    epoll_event ev;
    ev.events  = EPOLLIN | EPOLLET;
    ev.data.fd = sock_fd;

    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, sock_fd, &ev) == -1) {
        syslog(LOG_ERR, "[TCP] Error while socket configuration: %s\n", strerror(errno));
        return -1;
    }

    return sock_fd;
}

//! Handle new TCP client connection
void tcp_handle_conn(const epoll_event& ev, const int epoll_fd) {
    while (true) {
        // 1.Accept all client connection (get client file descriptor)
        sockaddr_in peer_addr;
        socklen_t   peer_addr_len;

        auto client_fd = accept(ev.data.fd, (sockaddr*)&peer_addr, &peer_addr_len);

        bool        ok;
        std::string client_addr = "";
        uint16_t    client_port;

        if (client_fd == -1) {
            if (errno != EAGAIN && errno != EWOULDBLOCK) {
                syslog(LOG_ERR, "[TCP] Error while accept client: %s\n", strerror(errno));
            }
            break; // accepted all clients

        } else {
            std::tie(ok, client_addr, client_port) = get_client_addr(client_fd);
            if (!ok) {
                syslog(LOG_ERR, "[TCP] Error while getting client IPv4, fd is %d\n\n", client_fd);
                close(client_fd);
                continue;
            } else {
                syslog(LOG_INFO,
                       "[TCP] Got connection client %s, client port is %d\n",
                       client_addr.c_str(),
                       client_port);

                std::unique_lock<std::mutex> lock(STORAGE.mtx);
                STORAGE.clients[client_addr] = true;
            }
        }

        const int client_fd_flags = fcntl(client_fd, F_GETFL, 0);
        if (client_fd_flags < 0) {
            syslog(LOG_ERR, "[TCP] Error while getting client fd flags: %s\n", strerror(errno));
            syslog(LOG_ERR, "[TCP] Server closed connection with %s\n\n", client_addr.c_str());

            close(client_fd);
            STORAGE.clients[client_addr] = false;

            continue;
        }
        if (fcntl(client_fd, F_SETFL, client_fd_flags | O_NONBLOCK) < 0) {
            syslog(
                LOG_ERR, "[TCP] Error while making client fd non blocking: %s\n", strerror(errno));
            syslog(LOG_ERR, "[TCP] Server closed connection with %s\n\n", client_addr.c_str());

            close(client_fd);
            STORAGE.clients[client_addr] = false;

            continue;
        }

        // 2.Registrate in epoll
        epoll_event client_ev;
        client_ev.events   = EPOLLIN | EPOLLET;
        client_ev.data.ptr = new ClientEvent{
            .addr = client_addr, .fd = client_fd, .protocol = ClientEvent::Protocol::TCP};

        if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, client_fd, &client_ev) == -1) {
            syslog(
                LOG_ERR, "[TCP] Error while registraing client fd in epoll: %s\n", strerror(errno));
            syslog(LOG_ERR, "[TCP] Server closed connection with %s\n\n", client_addr.c_str());

            delete (ClientEvent*)client_ev.data.ptr;
            close(client_fd);
            STORAGE.clients[client_addr] = false;

            continue;
        }
    }
}

//! Handle client message
void tcp_handle_msg(const epoll_event& ev) {
    const ClientEvent* ev_data = (const ClientEvent*)ev.data.ptr;
    if (ev_data->protocol != ClientEvent::Protocol::TCP) {
        return;
    }

    const auto [ok, client_addr, _] = get_client_addr(ev_data->fd); // can't be false
    assert(ok);                                                     // dbg only!

    while (true) {
        char buf[1024];

        ssize_t bytes_cnt = read(ev_data->fd, buf, sizeof(buf));

        if (bytes_cnt == -1 && errno == EAGAIN) {
            break;
        } else if (bytes_cnt == 0) {
            syslog(LOG_INFO, "[TCP] Client %s disconnected\n\n", client_addr.c_str());

            delete (ClientEvent*)ev.data.ptr;

            close(ev_data->fd);
            STORAGE.clients[client_addr] = false;

            break;
        } else {
            __tcp_handle_msg(ev_data, buf);
        }
    }
}

//! Get count of active clients
std::pair<int, int> tcp_get_clients_cnt() {
    std::unique_lock lock(STORAGE.mtx);
    const int        total     = STORAGE.clients.size();
    const int        connected = std::count_if(STORAGE.clients.begin(),
                                        STORAGE.clients.end(),
                                        [](const auto& item) -> bool { return item.second; });

    return {total, connected};
}

void __tcp_handle_msg(const ClientEvent* cl_ev, const char* msg) {
    auto send_fn = [](const ClientEvent* ev, const std::string& message) -> void {
        ssize_t bytes_cnt = send(ev->fd, message.c_str(), message.size(), 0);

        if (bytes_cnt == -1) {
            syslog(LOG_ERR, "[TCP] Can't send data to %s\n", ev->addr.c_str());
            syslog(LOG_ERR, "[TCP] Error is '%s'\n\n", strerror(errno));
        }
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

    send_fn(cl_ev, resposne);

    if (shutdown) {
        stop_server();
    }
}
