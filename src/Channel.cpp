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