#ifndef TCP_SERVER_H
#define TCP_SERVER_H

// C++ includes
#include <utility>

struct epoll_event;

/**
 * Create configurated TCP socket
 * @return socket file descriptor
 * @param port port
 * @param epoll_fd epoll file descriptor
 */
int tcp_create_socket(const int port, const int epoll_fd);

/**
 * Handle new TCP client connection
 * @param ev epoll event
 * @param epoll_fd epoll file descriptor
 */
void tcp_handle_conn(const epoll_event& ev, const int epoll_fd);

/**
 * Handle client message
 * @param ev epoll event
 */
void tcp_handle_msg(const epoll_event& ev);

/**
 * Get info about clients
 * @return info (first is total, second is active)
 */
std::pair<int, int> tcp_get_clients_cnt();

#endif