// lib includes
#include <server/server.h>

// relative includes
#include "tcp_server.h"
#include "udp_server.h"
#include "util.h"

// GNU C library includes
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/epoll.h>
#include <syslog.h>
#include <unistd.h>

// C++ includes
#include <atomic>
#include <csignal>
#include <cstring>
#include <iostream>
#include <thread>

constexpr int MAX_EPOLL_EVENTS_CNT = 50;

static int EPOLL_FD = -1;

static int UDP_SOCK_FD = -1;
static int TCP_SOCK_FD = -1;

//! Type describing server state
enum class ServerState { RUNNING = 0, STOPPING, STOPPED };

static std::atomic<ServerState> STATE;

//! Signal handler function
static void __signal_handler(int signum);

//! Create epoll multiplexer
static bool __prepare_epoll();

//! Run scheduler
static void __run();

//! Run server (it is a blocking function)
bool run_server(const int udp_port, const int tcp_port) {
    // 0.Signal handler
    std::signal(SIGINT, __signal_handler);
    std::signal(SIGTERM, __signal_handler);

    openlog("cpp-server", LOG_PID | LOG_CONS, LOG_USER);

    // 1.Prepare epoll
    if (!__prepare_epoll()) {
        return false;
    }

    // 2.UDP logic part configuration
    UDP_SOCK_FD = udp_create_socket(udp_port, EPOLL_FD);
    if (UDP_SOCK_FD == -1) {
        return false;
    }

    // 3.TCP logic part configuration
    TCP_SOCK_FD = tcp_create_socket(tcp_port, EPOLL_FD);
    if (TCP_SOCK_FD == -1) {
        return false;
    }

    // 4.Run separately
    std::thread server_thread(__run);
    server_thread.join();

    // 5.Close all sockets
    close(EPOLL_FD);
    close(UDP_SOCK_FD);
    close(TCP_SOCK_FD);

    return true;
}

//! Stop server
void stop_server() {
    STATE.store(ServerState::STOPPING);
    syslog(LOG_INFO, "Started shutdown...\n");
}

void __signal_handler(int signum) {
    syslog(LOG_INFO, "Interrupt signal (%d) received\n", signum);
    stop_server();
}

bool __prepare_epoll() {
    // 1.Creation
    EPOLL_FD = epoll_create1(0);
    if (EPOLL_FD < 0) {
        syslog(LOG_ERR, "Can't create epoll file descriptor\n");
        return false;
    }

    // 2.Configuration
    int flags = fcntl(EPOLL_FD, F_GETFL, 0);
    if (flags == -1) {
        syslog(LOG_ERR, "Can't set flags to epoll file descriptor\n");
        return false;
    }

    if (fcntl(EPOLL_FD, F_SETFL, flags | O_NONBLOCK) == -1) {
        syslog(LOG_ERR, "Can't set non blocking option to epoll file descriptor\n");
        return false;
    }

    return true;
}

void __run() {
    STATE.store(ServerState::RUNNING);
    syslog(LOG_INFO, "Starting server...\n");
    while (STATE.load() != ServerState::STOPPED) {
        epoll_event events[MAX_EPOLL_EVENTS_CNT] = {};

        int fd_cnt = epoll_wait(EPOLL_FD, events, MAX_EPOLL_EVENTS_CNT, 0);

        for (int i = 0; i < fd_cnt; ++i) {
            // Handle NEW connections only in case when server is RUNNING
            if (events[i].data.fd == TCP_SOCK_FD && STATE.load() == ServerState::RUNNING) {
                tcp_handle_conn(events[i], EPOLL_FD);
            } else if (events[i].data.fd == UDP_SOCK_FD && STATE.load() == ServerState::RUNNING) {
                udp_handle_conn(events[i]);
            } else {
                // Handle client requests always (all client connections must be handled)
                tcp_handle_msg(events[i]);
            }
        }

        if (STATE.load() == ServerState::STOPPING) {
            const auto [_, tcp_connected] = tcp_get_clients_cnt();

            // we can stop in case all connections done
            if (tcp_connected == 0) {
                STATE.store(ServerState::STOPPED);
            }
        }
    }
    syslog(LOG_INFO, "Server stopped\n");
}
