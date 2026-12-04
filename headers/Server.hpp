#ifndef SERVER_HPP
#define SERVER_HPP

#include "Client.hpp"
#include <string>
#include <vector>
#include <map>
#include <poll.h>

class Server {
private:
    int _port; //dinlenecek port no
    std::string _password; //şifresi
    int _server_fd; //yeni bağlantıları karşılayan soket no
    std::vector<struct pollfd> _fds; //aktif sokt listesi, hangi numaralı hattan veri geldi ona bakar
    std::map<int, Client> _clients; //soket no dan clienta ulaşmayı sağlar, o hattın ucundaki kişi kim ona bakar
    
    //gğvelik sebebyile bellekte kopyalanmasın diye consları privte yazıyoruz böylece ort kuralını da bozmuyor
    Server();
    Server(const Server &src);
    Server &operator=(const Server &src);
    
    void setupSocket();
    void acceptNewClient();
    void handleClientData(size_t index);
	bool handleCommand(int client_fd, const std::string& line);
	void sendReply(int client_fd, const std::string& message);
	void removeClient(int clint_fd);
    
public:
    Server(int port, const std::string& password);
    ~Server();

    void start();
};

#endif