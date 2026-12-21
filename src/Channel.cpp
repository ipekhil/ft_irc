#include "Channel.hpp"

Channel::Channel() : _name(""), _topic("") {}

Channel::Channel(const std::string &name) : _name(name), _topic("") {}

Channel::Channel(const Channel &other) 
    : _name(other._name),
      _topic(other._topic),
      _members(other._members),
      _operators(other._operators) {}

Channel &Channel::operator=(const Channel &other) {
    if (this != &other) {
        _name = other._name;
        _topic = other._topic;
        _members = other._members;
        _operators = other._operators;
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