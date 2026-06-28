#include <iostream>
#include <cstdint>
#include <cstdlib>
#include "server.hpp"


int main(int argc, char* argv[]) {
    uint16_t port = 6380;  // default port (6379 is real Redis)

    if (argc > 1) {
        port = static_cast<uint16_t>(std::atoi(argv[1]));
    }

    std::cout << "mini-redis starting on port " << port << std::endl;

    Server sv(port);

    sv.run();

    return 0;
}
