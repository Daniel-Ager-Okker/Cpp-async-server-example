#ifndef UDP_SERVER_H
#define UDP_SERVER_H

struct epoll_event;

/**
 * Create configurated UD{} socket
 * @return socket file descriptor
 * @param port port
 * @param epoll_fd epoll file descriptor
 */
int udp_create_socket(const int port, const int epoll_fd);

/**
 * Handle new UDP client connection
 * @param ev epoll event
 */
void udp_handle_conn(const epoll_event& ev);

/**
 * Get info about clients
 * @return count of uniqe clients tah was connected at least once
 */
int udp_get_clients_cnt();

#endif