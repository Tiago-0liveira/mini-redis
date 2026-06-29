#include "command.hpp"
#include <unordered_map>

static const std::unordered_map<std::string, CommandType> CommandTypeStrings = { 
	{ "SET", CommandType::SET },
	{ "GET", CommandType::GET },
	{ "DEL", CommandType::DEL },
};

std::optional<CommandType> commandTypeFromString(const std::string& string)
{
	if (string.size() < 3) return std::nullopt;
	
	for (const auto &[key, val] : CommandTypeStrings)
	{
		if (string == key) return val;
	}

	return std::nullopt;
}

std::string commandTypeToString(CommandType type)
{
	for (const auto &[key, val] : CommandTypeStrings)
	{
		if (val == type) return key;
	}
	return "";
}


Command::Command(const std::vector<std::string>& deconstructed_command)
{
	size_t vec_size = deconstructed_command.size();
	if (vec_size < 2) return ;
	auto commandType = commandTypeFromString(deconstructed_command[0]);
	if (!commandType) return;

	type = *commandType;
	switch (type) {
		case CommandType::SET:
			if (vec_size != 3) break;
			key = deconstructed_command[1];
			val = deconstructed_command[2];
			break;
		case CommandType::GET:
		case CommandType::DEL:
			if (vec_size != 2) break;
			key = deconstructed_command[1];
			break;
	}

}