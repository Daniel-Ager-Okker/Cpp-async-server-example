#ifndef SERVER_H
#define SERVER_H

/**
 * Run server (it is a blocking function)
 * @param udp_port port number for listeting UDP messages
 * @param tcp_port port number fir listening TCP messages
 * @return success flag
 */
bool run_server(const int udp_port, const int tcp_port);

/**
 * Stop server
 */
void stop_server();

#endif