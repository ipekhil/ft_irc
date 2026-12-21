#include "Server.hpp"

void Server::cmdJoin(int client_fd, const std::vector<std::string>& args) {
    (void)client_fd;
    (void)args;
}

void Server::cmdPart(int client_fd, const std::vector<std::string>& args) {
    (void)client_fd;
    (void)args;
}

void Server::cmdPrivmsg(int client_fd, const std::vector<std::string>& args) {
    (void)client_fd;
    (void)args;
}