#ifndef SERVER_HPP
#define SERVER_HPP

#include <string>


class Server
{
public:
    Server(int port): port(port) {}

    bool addHandler(std::string path, bool (*handler)(void));
    void run();

private:
    int port;
};

#endif // SERVER_HPP
