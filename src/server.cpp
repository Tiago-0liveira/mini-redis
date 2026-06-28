#include "server.hpp"
#include "command.hpp"
#include "command_parser.hpp"

#include <iostream>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <string.h>

void Server::run()
{
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);

    if (bind(server_fd, (sockaddr*)&addr, sizeof(addr)) < 0)
    {
        std::cout << "Could not bind!\n";
        return ;
    }
    
    if (listen(server_fd, 10) < 0)
    {
        std::cout << "Could not listen!\n";
        return ;
    }

    std::cout << "Listening on port " << port << "\n";
    sockaddr_in client_addr{};
    socklen_t client_len = sizeof(client_addr);

    while (true) {
    	bzero(&client_addr, client_len);
    
        int client_fd = accept(server_fd, (sockaddr*)&client_addr, &client_len);
        std::cout << "client_fd: " << client_fd << std::endl;

        char buffer[4096]{};
        ssize_t bytes = read(client_fd, buffer, sizeof(buffer) - 1);
        
        std::cout << "Received: " << bytes << "bytes:  " << buffer << "\n";
        std::string cmd_buffer(buffer);
        
        CommandParser parser(cmd_buffer);
        
        const char* response = "HTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\nOK";
        write(client_fd, response, strlen(response));
        close(client_fd);
    }

    close(server_fd);
}