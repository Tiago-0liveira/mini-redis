#ifndef COMMAND_HPP
#define COMMAND_HPP

#include <string>
#include <unordered_map>
#include <vector>
#include <optional>

enum CommandType 
{
	SET,
	GET,
	DEL,
};

std::optional<CommandType> commandTypeFromString(const std::string& string);
std::string commandTypeToString(CommandType type);

class Command
{
public:
	Command(CommandType type, const std::string& key): type(type), key(key) {}
	Command(CommandType type, const std::string& key, const std::string &val): type(type), key(key), val(val) {}
	Command(const std::vector<std::string>& deconstructed_command);

	CommandType type;
	std::string key;
	std::string val;
};

#endif