#ifndef SERVER_HPP
#define SERVER_HPP

#include "Client.hpp"
#include "Channel.hpp"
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
    std::map<std::string, Channel> _channels;//anahtar odanın adını, değer kanalı ifade eder, odayı bulmak içinb kulllanılır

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
    

	//hilal
	void cmdJoin(int client_fd, const std::vector<std::string>& args);
	void cmdPart(int client_fd, const std::vector<std::string>& args);
	void cmdPrivmsg(int client_fd, const std::vector<std::string>& args);

	//miray
	void cmdKick(int client_fd, const std::vector<std::string>& args);
	void cmdInvite(int client_fd, const std::vector<std::string>& args);
	void cmdTopic(int client_fd, const std::vector<std::string>& args);
	void cmdMode(int client_fd, const std::vector<std::string>& args);
	void broadcast(const Channel& ch, const std::string& msg); // kanaldaki herkese mesaj
	int  getFdByNick(const std::string& nick);// nick'ten fd bulur
public:
    Server(int port, const std::string& password);
    ~Server();

    void start();
};

#endif