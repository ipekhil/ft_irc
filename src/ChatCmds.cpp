#include "Server.hpp"

void Server::cmdJoin(int client_fd, const std::vector<std::string>& args) {
	if(args.empty()) {//sadece JOIN yazılıp oda adı yazılmadıysa
		sendReply(client_fd, ":ircserv 461 * JOIN :Not enough parameters");
        return ;
	}
	std::string chName = args[0];
    if (chName.empty() || chName[0] != '#') {//oda adı boşsa veya # ile başlamıyorsa hata verir
        sendReply(client_fd, ":ircserv 403 * " + chName + " :No such channel");
        return;
    }
	//oda yeni mi diye kontrol ediyor
	bool isNew = (_channels.find(chName) == _channels.end());
    if (isNew)
        _channels.insert(std::make_pair(chName, Channel(chName)));//yeniyse channel mapine ekler

    Channel& ch = _channels.find(chName)->second;//oda mapte kesin var. ilk parametre ad, ikinci parametre odanın kendisiydi, odayı refere ediyoruz
    if (ch.isMember(client_fd))
        return;//zzaten üyeyse bir şey yapma

	// hata mesajlarında nick lazım diye client'ı buraya taşıdım
	Client& client = _clients.find(client_fd)->second;
	std::string nick = client.getNickname();

	if (!isNew) {
		// +i açıksa sadece davetli olanlar girebilir
		if (ch.isInviteOnly() && !ch.isInvited(client_fd)) {
			sendReply(client_fd, ":ircserv 473 " + nick + " " + chName + " :Cannot join channel (+i)");
			return;
		}
		// +k açıksa args[1] ile şifre eşleşmeli
		if (!ch.getKey().empty()) {
			std::string key = (args.size() > 1) ? args[1] : "";
			if (key != ch.getKey()) {
				sendReply(client_fd, ":ircserv 475 " + nick + " " + chName + " :Cannot join channel (+k)");
				return;
			}
		}
		// +l açıksa (0'dan büyükse) oda dolduysa almıyorum
		if (ch.getLimit() > 0 && ch.getMembers().size() >= ch.getLimit()) {
			sendReply(client_fd, ":ircserv 471 " + nick + " " + chName + " :Cannot join channel (+l)");
			return;
		}
	}
    ch.addMember(client_fd);//yeni üyeyse üye listesine ekle
	ch.removeInvite(client_fd); // davetle girdiyse tek kullanımlık olsun
    if (isNew)//ve ilkse operatör yap
        ch.addOperator(client_fd);

	// mesajın başında kimin girdiğini yazmak için client bilgilerini aldım
	//Client& client = _clients.find(client_fd)->second; üste taşıdık
	std::string prefix = ":" + client.getNickname() + "!" + client.getUsername() + "@localhost";
	std::string joinMsg = prefix + " JOIN " + chName;

	// addMember üstte çalıştığı için giren kişi de burada var; irssi bu onayı görmeden sekme açmıyor
	// önce sunucudan onay bekliyor
	const std::set<int>& members = ch.getMembers();
	for (std::set<int>::const_iterator it = members.begin(); it != members.end(); ++it) {
		sendReply(*it, joinMsg);
	}
	// topic sadece yeni girene gider; boşsa 331, doluysa 332 yolluyorum
	if (ch.getTopic().empty())
		sendReply(client_fd, ":ircserv 331 " + client.getNickname() + " " + chName + " :No topic is set");
	else
		sendReply(client_fd, ":ircserv 332 " + client.getNickname() + " " + chName + " :" + ch.getTopic());

	// odadaki herkesin nick'ini tek satırda topluyorum (elimizde sadece fd olduğu için _clients'tan okuyoruz)
	std::string names;
	for (std::set<int>::const_iterator it = members.begin(); it != members.end(); ++it) {
		std::map<int, Client>::const_iterator cit = _clients.find(*it);
		if (cit == _clients.end())
			continue; // ne olur ne olmaz rehberde yoksa patlamasın
		if (!names.empty())
			names += " ";
		if (ch.isOperator(*it))
			names += "@"; // op olanın başına @ koyuyorum, irssi yöneticiyi buradan anlıyor
		names += cit->second.getNickname();
	}
	sendReply(client_fd, ":ircserv 353 " + client.getNickname() + " = " + chName + " :" + names);
	// liste bitti sinyali, bunu yollamazsak irssi hâlâ isimlerin devamını bekliyor sanıyor
	sendReply(client_fd, ":ircserv 366 " + client.getNickname() + " " + chName + " :End of /NAMES list");
}

void Server::cmdPart(int client_fd, const std::vector<std::string>& args) {
	// oda adı hiç yazılmadıysa hata
	if (args.empty()) {
		sendReply(client_fd, ":ircserv 461 * PART :Not enough parameters");
		return;
	}

	std::string chName = args[0];
	//önce oda mapte var mı diye bakıyor yoksa hata dönüp çıkıyor
	std::map<std::string, Channel>::iterator chIt = _channels.find(chName);
	if (chIt == _channels.end()) {
		sendReply(client_fd, ":ircserv 403 * " + chName + " :No such channel");
		return;
	}

	//& kopyası değil asıl oda üzerinde değişiklik yapmayı sağlıyor
	Channel& ch = chIt->second;
	Client& client = _clients.find(client_fd)->second;
	// oda var ama kişi bu odada değilse
	if (!ch.isMember(client_fd)) {
		sendReply(client_fd, ":ircserv 442 " + client.getNickname() + " " + chName + " :You're not on that channel");
		return;
	}

	//çıkış duyurusu->irssi bunu görmeden kanal sekmesini kapatmaz
	std::string prefix = ":" + client.getNickname() + "!" + client.getUsername() + "@localhost";
	std::string partMsg = prefix + " PART " + chName;

	// kişiyi silmeden önce odadaki herkese (çıkan dahil) yolluyoruz
	const std::set<int>& members = ch.getMembers();
	for (std::set<int>::const_iterator it = members.begin(); it != members.end(); ++it) {
		sendReply(*it, partMsg);
	}

	// şimdi hem üye hem op listesinden siliyorum (tekrar girerse eski op yetkisi kalmasın)
	ch.removeMember(client_fd);
	ch.removeOperator(client_fd);

	//odada kimse kalmadıysa hafızada boş oda durmasın diye mapten komple siliyorum
	if (ch.getMembers().empty())
		_channels.erase(chIt);
}

void Server::cmdPrivmsg(int client_fd, const std::vector<std::string>& args) {
	Client& client = _clients.find(client_fd)->second;
	std::string nick = client.getNickname();

	// hedef hiç gelmediyse hata
	if (args.empty() || args[0].empty()) {
		sendReply(client_fd, ":ircserv 411 " + nick + " :No recipient given (PRIVMSG)");
		return;
	}
	// hedef var ama mesaj metni yoksa
	if (args.size() < 2 || args[1].empty()) {
		sendReply(client_fd, ":ircserv 412 " + nick + " :No text to send");
		return;
	}

	std::string target = args[0];
	std::string text = args[1];
	std::string prefix = ":" + nick + "!" + client.getUsername() + "@localhost";
	std::string fullMsg = prefix + " PRIVMSG " + target + " :" + text;

	// # ile başlıyorsa kanala,başlamıyorsa tek kişiye mesaj
	if (target[0] == '#') {
		std::map<std::string, Channel>::iterator chIt = _channels.find(target);
		if (chIt == _channels.end()) {
			sendReply(client_fd, ":ircserv 403 " + nick + " " + target + " :No such channel");
			return;
		}
		Channel& ch = chIt->second;
		// bu odada değilsem mesaj atamam
		if (!ch.isMember(client_fd)) {
			sendReply(client_fd, ":ircserv 404 " + nick + " " + target + " :Cannot send to channel");
			return;
		}
		// kendim hariç herkese yolluyorum, yoksa irssi yazdığımı iki kere gösterir
		const std::set<int>& members = ch.getMembers();
		for (std::set<int>::const_iterator it = members.begin(); it != members.end(); ++it) {
			if (*it != client_fd)
				sendReply(*it, fullMsg);
		}
	} else {
		// _clients mapinde key fd olduğu için nicki bulana kadar tek tek bakıyorum
		int targetFd = -1;
		for (std::map<int, Client>::const_iterator it = _clients.begin(); it != _clients.end(); ++it) {
			if (it->second.getNickname() == target) {
				targetFd = it->first;
				break; // bulunca boşuna dönmeye devam etmeyelim
			}
		}
		if (targetFd == -1) {
			sendReply(client_fd, ":ircserv 401 " + nick + " " + target + " :No such nick/channel");
			return;
		}
		sendReply(targetFd, fullMsg);
	}
}