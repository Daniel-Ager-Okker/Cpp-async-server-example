// C++ includes
#include <cstring>
#include <format>
#include <iostream>

// GNU C library incldues
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

int main(int argc, char** argv) {
    if (argc != 4) {
        std::cerr << "Usage: ip_address port command" << std::endl;
        return -1;
    }

    const char* server_ip = argv[1];
    const int   port      = atoi(argv[2]);
    const char* command   = argv[3];

    int client_socket = socket(AF_INET, SOCK_DGRAM, 0);
    if (client_socket < 0) {
        std::cerr << "Error creating socket" << std::endl;
        return -1;
    }

    timeval timeout;
    timeout.tv_sec  = 5;
    timeout.tv_usec = 0;

    if (setsockopt(client_socket, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
        std::cerr << "Error configuring socket" << std::endl;
        close(client_socket);
        return -1;
    }

    sockaddr_in server_addr;
    server_addr.sin_family      = AF_INET;
    server_addr.sin_port        = htons(port);
    server_addr.sin_addr.s_addr = inet_addr(server_ip);

    if (sendto(client_socket,
               command,
               strlen(command),
               0,
               (sockaddr*)&server_addr,
               sizeof(server_addr)) < 0) {
        std::cerr << "Error sending data to server\n";
        close(client_socket);
        return -1;
    }

    socklen_t server_addrLen = sizeof(server_addr);
    char      buffer[1024];

    int bytes_received = recvfrom(
        client_socket, buffer, sizeof(buffer) - 1, 0, (sockaddr*)&server_addr, &server_addrLen);

    if (bytes_received < 0) {
        std::cerr << "Error receiving server response (" << strerror(errno) << ")\n";
        return -1;
    }

    buffer[bytes_received] = '\0';
    std::cout << "Server reply: " << buffer << std::endl;

    close(client_socket);

    return 0;
}