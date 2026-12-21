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
	
	bool          _inviteOnly;
	bool          _topicRestricted;
	std::string   _key;
	size_t        _limit;
	std::set<int> _invited;


public:
	Channel();
	Channel(const std::string &name);
	Channel(const Channel &other);
	Channel &operator=(const Channel &other);
	~Channel();

	void addMember(int fd);
	void removeMember(int fd);
	bool isMember(int fd) const;

	void addOperator(int fd);
	void removeOperator(int fd);
	bool isOperator(int fd) const;

	const std::string& getName() const;
	const std::string& getTopic() const;
	void setTopic(const std::string& topic);
	const std::set<int>& getMembers() const;

	bool isInviteOnly() const;       void setInviteOnly(bool v);
	bool isTopicRestricted() const;  void setTopicRestricted(bool v);
	const std::string& getKey() const; void setKey(const std::string& k);
	size_t getLimit() const;         void setLimit(size_t l);
	void addInvite(int fd);  bool isInvited(int fd) const;  void removeInvite(int fd);
};


#endif