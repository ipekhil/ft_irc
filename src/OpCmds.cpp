#include "Server.hpp"
#include <cstdlib>
#include <sstream>

// Kanaldaki herkese aynı mesajı gönderir
void Server::broadcast(const Channel& ch, const std::string& msg) {
    const std::set<int>& m = ch.getMembers();
    for (std::set<int>::const_iterator it = m.begin(); it != m.end(); ++it)
        sendReply(*it, msg);
}

// Nick'e göre fd bulur, yoksa -1 döner
int Server::getFdByNick(const std::string& nick) {
    for (std::map<int, Client>::iterator it = _clients.begin(); it != _clients.end(); ++it)
        if (it->second.getNickname() == nick)
            return it->first;
    return -1;
}

// TOPIC #kanal [:yeni konu]
void Server::cmdTopic(int client_fd, const std::vector<std::string>& args) {
    std::string nick = _clients[client_fd].getNickname();
    if (args.empty()) {
        sendReply(client_fd, ":ircserv 461 " + nick + " TOPIC :Not enough parameters");
        return;
    }
    std::map<std::string, Channel>::iterator it = _channels.find(args[0]);
    if (it == _channels.end()) {
        sendReply(client_fd, ":ircserv 403 " + nick + " " + args[0] + " :No such channel");
        return;
    }
    Channel& ch = it->second;
    if (!ch.isMember(client_fd)) {
        sendReply(client_fd, ":ircserv 442 " + nick + " " + args[0] + " :You're not on that channel");
        return;
    }
    if (args.size() == 1) { // sadece göster
        if (ch.getTopic().empty())
            sendReply(client_fd, ":ircserv 331 " + nick + " " + args[0] + " :No topic is set");
        else
            sendReply(client_fd, ":ircserv 332 " + nick + " " + args[0] + " :" + ch.getTopic());
        return;
    }
    if (ch.isTopicRestricted() && !ch.isOperator(client_fd)) { // +t açıksa sadece operatör
        sendReply(client_fd, ":ircserv 482 " + nick + " " + args[0] + " :You're not channel operator");
        return;
    }
    ch.setTopic(args[1]);
    broadcast(ch, ":" + nick + " TOPIC " + args[0] + " :" + args[1]);
}

// INVITE nick #kanal
void Server::cmdInvite(int client_fd, const std::vector<std::string>& args) {
    std::string nick = _clients[client_fd].getNickname();
    if (args.size() < 2) {
        sendReply(client_fd, ":ircserv 461 " + nick + " INVITE :Not enough parameters");
        return;
    }
    int target_fd = getFdByNick(args[0]);
    if (target_fd == -1) {
        sendReply(client_fd, ":ircserv 401 " + nick + " " + args[0] + " :No such nick");
        return;
    }
    std::map<std::string, Channel>::iterator it = _channels.find(args[1]);
    if (it == _channels.end()) {
        sendReply(client_fd, ":ircserv 403 " + nick + " " + args[1] + " :No such channel");
        return;
    }
    Channel& ch = it->second;
    if (!ch.isMember(client_fd)) {
        sendReply(client_fd, ":ircserv 442 " + nick + " " + args[1] + " :You're not on that channel");
        return;
    }
    if (ch.isInviteOnly() && !ch.isOperator(client_fd)) {
        sendReply(client_fd, ":ircserv 482 " + nick + " " + args[1] + " :You're not channel operator");
        return;
    }
    if (ch.isMember(target_fd)) {
        sendReply(client_fd, ":ircserv 443 " + nick + " " + args[0] + " " + args[1] + " :is already on channel");
        return;
    }
    ch.addInvite(target_fd);
    sendReply(client_fd, ":ircserv 341 " + nick + " " + args[0] + " " + args[1]); // davet edene onay
    sendReply(target_fd, ":" + nick + " INVITE " + args[0] + " " + args[1]);    // davet edilene bildirim
}

// KICK #kanal nick [:sebep]
void Server::cmdKick(int client_fd, const std::vector<std::string>& args) {
    std::string nick = _clients[client_fd].getNickname();
    if (args.size() < 2) {
        sendReply(client_fd, ":ircserv 461 " + nick + " KICK :Not enough parameters");
        return;
    }
    std::map<std::string, Channel>::iterator it = _channels.find(args[0]);
    if (it == _channels.end()) {
        sendReply(client_fd, ":ircserv 403 " + nick + " " + args[0] + " :No such channel");
        return;
    }
    Channel& ch = it->second;
    if (!ch.isMember(client_fd)) {
        sendReply(client_fd, ":ircserv 442 " + nick + " " + args[0] + " :You're not on that channel");
        return;
    }
    if (!ch.isOperator(client_fd)) {
        sendReply(client_fd, ":ircserv 482 " + nick + " " + args[0] + " :You're not channel operator");
        return;
    }
    int target_fd = getFdByNick(args[1]);
    if (target_fd == -1 || !ch.isMember(target_fd)) {
        sendReply(client_fd, ":ircserv 441 " + nick + " " + args[1] + " " + args[0] + " :They aren't on that channel");
        return;
    }
    std::string reason = (args.size() > 2) ? args[2] : nick;
    broadcast(ch, ":" + nick + " KICK " + args[0] + " " + args[1] + " :" + reason); // önce herkese (atılan dahil) haber ver
    ch.removeMember(target_fd);                                                    // sonra çıkar
    if (ch.getMembers().empty())                                                   // kanal boş kaldıysa sil
        _channels.erase(it);
}

// MODE #kanal [+/-itkol] [parametreler...]
void Server::cmdMode(int client_fd, const std::vector<std::string>& args) {
    std::string nick = _clients[client_fd].getNickname();
    if (args.empty()) {
        sendReply(client_fd, ":ircserv 461 " + nick + " MODE :Not enough parameters");
        return;
    }
    if (args[0][0] != '#') // kullanıcı modu (irssi bağlanınca "MODE nick +i" yollar), görmezden gel
        return;
    std::map<std::string, Channel>::iterator it = _channels.find(args[0]);
    if (it == _channels.end()) {
        sendReply(client_fd, ":ircserv 403 " + nick + " " + args[0] + " :No such channel");
        return;
    }
    Channel& ch = it->second;

    if (args.size() == 1) { // sadece mevcut modları göster
        std::string modes = "+";
        if (ch.isInviteOnly()) modes += "i";
        if (ch.isTopicRestricted()) modes += "t";
        if (!ch.getKey().empty()) modes += "k";
        if (ch.getLimit() > 0) modes += "l";
        sendReply(client_fd, ":ircserv 324 " + nick + " " + args[0] + " " + modes);
        return;
    }
    if (!ch.isOperator(client_fd)) {
        sendReply(client_fd, ":ircserv 482 " + nick + " " + args[0] + " :You're not channel operator");
        return;
    }

    const std::string& flags = args[1];
    size_t p = 2;               // sıradaki parametrenin indeksi
    bool adding = true;         // + mı - mi
    std::string applied;        // uygulanan modlar (herkese bildirmek için)
    std::string appliedParams;  // onların parametreleri
    char lastSign = 0;

    for (size_t i = 0; i < flags.size(); ++i) {
        char f = flags[i];
        if (f == '+' || f == '-') { adding = (f == '+'); continue; }

        bool ok = true;
        if (f == 'i')
            ch.setInviteOnly(adding);
        else if (f == 't')
            ch.setTopicRestricted(adding);
        else if (f == 'k') {
            if (adding) {
                if (p >= args.size()) { ok = false; }
                else { ch.setKey(args[p]); appliedParams += " " + args[p]; ++p; }
            } else
                ch.setKey("");
        }
        else if (f == 'l') {
            if (adding) {
                if (p >= args.size()) { ok = false; }
                else {
                    int n = std::atoi(args[p].c_str());
                    if (n <= 0) ok = false;
                    else { ch.setLimit(n); appliedParams += " " + args[p]; }
                    ++p;
                }
            } else
                ch.setLimit(0);
        }
        else if (f == 'o') {
            if (p >= args.size()) { ok = false; }
            else {
                int t = getFdByNick(args[p]);
                if (t == -1 || !ch.isMember(t)) {
                    sendReply(client_fd, ":ircserv 441 " + nick + " " + args[p] + " " + args[0] + " :They aren't on that channel");
                    ok = false;
                } else {
                    if (adding) ch.addOperator(t); else ch.removeOperator(t);
                    appliedParams += " " + args[p];
                }
                ++p;
            }
        }
        else {
            sendReply(client_fd, ":ircserv 472 " + nick + " " + std::string(1, f) + " :is unknown mode char to me");
            ok = false;
        }

        if (ok) {
            char sign = adding ? '+' : '-';
            if (sign != lastSign) { applied += sign; lastSign = sign; }
            applied += f;
        }
    }
    if (!applied.empty()) // bir şey değiştiyse herkese bildir
        broadcast(ch, ":" + nick + " MODE " + args[0] + " " + applied + appliedParams);
}
