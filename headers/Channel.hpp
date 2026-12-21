#ifndef CHANNEL_HPP
# define CHANNEL_HPP
#include <string>
#include <set>

class Channel
{
private:
	std::string _name;
	std::string _topic;
	std::set<int> _members;
	std::set<int> _operators;


public:
	Channel();
	Channel(const std::string &name);
	Channel(const Channel &other);
	Channel &operator=(const Channel &other);
	~Channel();
};


#endif