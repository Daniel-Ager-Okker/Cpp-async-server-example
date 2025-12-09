// GNU C library
#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/uio.h>
#include <sys/wait.h>
#include <unistd.h>

// C++ includes
#include <format>
#include <fstream>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    if (argc != 4) {
        std::cerr << "Usage: ip_address port command" << std::endl;
        return -1;
    }

    const char* server_ip = argv[1];
    const int   port      = atoi(argv[2]);
    const char* command   = argv[3];

    hostent* host = gethostbyname(server_ip);

    sockaddr_in server_sock_addr;

    server_sock_addr.sin_family      = AF_INET;
    server_sock_addr.sin_addr.s_addr = inet_addr(inet_ntoa(*(in_addr*)*host->h_addr_list));
    server_sock_addr.sin_port        = htons(port);

    int client_fd = socket(AF_INET, SOCK_STREAM, 0);

    int status = connect(client_fd, (sockaddr*)&server_sock_addr, sizeof(server_sock_addr));
    if (status < 0) {
        std::cout << "Error connecting to server!" << std::endl;
        return -1;
    }
    std::cout << "Connected to the server!" << std::endl;

    int bytes_read    = 0;
    int bytes_written = 0;

    bytes_written += send(client_fd, command, strlen(command), 0);
    std::cout << "Waiting for server response..." << std::endl;

    char response[1024];
    bytes_read += recv(client_fd, response, sizeof(response), 0);
    response[bytes_read] = '\0';

    std::cout << "Server reply: " << response << std::endl;

    close(client_fd);

    return 0;
}