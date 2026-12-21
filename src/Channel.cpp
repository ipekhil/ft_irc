#include "Channel.hpp"

Channel::Channel() : _name(""), _topic("")
{
	_inviteOnly = false;
	_topicRestricted = false;
	_key = "";
	_limit = 0; // 0 = üye sınırı yok demek
}

Channel::Channel(const std::string &name) : _name(name), _topic("")
{
	_inviteOnly = false;
	_topicRestricted = false;
	_key = "";
	_limit = 0; // 0 = üye sınırı yok demek
}

Channel::Channel(const Channel &other) 
    : _name(other._name),
      _topic(other._topic),
      _members(other._members),
      _operators(other._operators) 
	{
		_inviteOnly = other._inviteOnly;
		_topicRestricted = other._topicRestricted;
		_key = other._key;
		_limit = other._limit;
		_invited = other._invited;
	  }

Channel &Channel::operator=(const Channel &other) {
    if (this != &other) {
        _name = other._name;
        _topic = other._topic;
        _members = other._members;
        _operators = other._operators;

		_inviteOnly = other._inviteOnly;
		_topicRestricted = other._topicRestricted;
		_key = other._key;
		_limit = other._limit;
		_invited = other._invited;
    }
    return *this;
}

Channel::~Channel() {}

void Channel::addMember(int fd)
{
	_members.insert(fd);
}
void Channel::removeMember(int fd)
{
	_members.erase(fd);
	_operators.erase(fd);
}
bool Channel::isMember(int fd) const
{
	return _members.find(fd) != _members.end();
}

void Channel::addOperator(int fd)
{
	_operators.insert(fd);
}

void Channel::removeOperator(int fd)
{
	_operators.erase(fd);
}

bool Channel::isOperator(int fd) const
{
	return _operators.find(fd) != _operators.end();
}

const std::string& Channel::getName() const
{
	return _name;
}
const std::string& Channel::getTopic() const
{
	return _topic;
}
void Channel::setTopic(const std::string& topic)
{
	_topic = topic;
}
const std::set<int>& Channel::getMembers() const
{
	return _members;
}

bool Channel::isInviteOnly() const { return _inviteOnly; }
bool Channel::isTopicRestricted() const { return _topicRestricted; }
const std::string& Channel::getKey() const { return _key; }
size_t Channel::getLimit() const { return _limit; }

void Channel::setInviteOnly(bool value) { _inviteOnly = value; }
void Channel::setTopicRestricted(bool value) { _topicRestricted = value; }
void Channel::setKey(const std::string& key) { _key = key; }
void Channel::setLimit(size_t limit) { _limit = limit; }

// davetli fd'yi sete atıyorum; zaten varsa set tekrar eklemiyor
void Channel::addInvite(int client_fd) { _invited.insert(client_fd); }

// davet listesinde var mı diye bakıyorum
bool Channel::isInvited(int client_fd) const {
	return _invited.find(client_fd) != _invited.end();
}

// davetle girdikten veya çıkınca eski daveti siliyorum
void Channel::removeInvite(int client_fd) {
	_invited.erase(client_fd);
}