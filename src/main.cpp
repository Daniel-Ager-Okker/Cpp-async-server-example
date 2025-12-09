// lib includes
#include <server/server.h>

// C++ includes
#include <iostream>

int main() {
    if (!run_server(3182, 3181)) {
        std::cerr << "Server was not started\n";
        return -1;
    }
    return 0;
}