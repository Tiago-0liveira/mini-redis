#include "command_parser.hpp"

#include <cstddef>
#include <optional>
#include <string.h>


const std::string CommandParser::padding = std::string("\r\n");

const std::vector<std::string>& CommandParser::get_parsed_arguments() const
{
	return this->parsed_arguments;
}

inline size_t CommandParser::extract_number(const std::string& string, size_t start_index)
{
	size_t num = 0;
	size_t string_size = string.size();
	size_t index = start_index;
	while (index < string_size && isdigit(string[index]))
	{
		num = num * 10 + string[index++] - '0';
	}
	this->index += index - start_index;
	return num;
}
inline int CommandParser::extract_words_number(const std::string& string)
{
	if (string.size() == 0) return 0;
	if ((index == 0 && string[index] != '*') || (index != 0 && string[index] != '$')) return -1;
	index++;

	size_t num = extract_number(string, index);

	if (!advance_padding(string)) return -1;

	return num;
}

bool CommandParser::advance_padding(const std::string &string)
{
	for (size_t i = 0; i < padding.size(); i++)
	{
		if (string[index++] != padding[i]) return false;
	}
	return true;
}
std::optional<std::string> CommandParser::extract_string(const std::string &string, size_t size)
{
	if (string.size() - index + size + 1 <= 0) return std::nullopt;
	std::string res;
	res.resize(size);
	for (size_t i = 0; i < size && index < string.size(); i++)
	{
		res[i] = string[index++];
	}
	return std::make_optional(res);
}

CommandParser::CommandParser(const std::string& string): index(0)
{
	size_t string_size = string.size();
	int num = extract_words_number(string);
	if (num <= 0)
	{
		return;
	}
	parsed_arguments.reserve(num);

	while (index < string_size && num > 0)
	{
		int arg_size = extract_words_number(string);
		if (arg_size < 0) return;

		auto arg = extract_string(string, static_cast<size_t>(arg_size));
		if (!arg) return;

		if (!advance_padding(string)) return;

		parsed_arguments.push_back(std::move(*arg));

		num--;
	}
}

void CommandParser::clear()
{
	index = 0;
	parsed_arguments.clear();
}
