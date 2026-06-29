#include "response_builder.hpp"
#include "command_parser.hpp"


std::string ResponseBuilder::ok()
{
	return "+OK" + CommandParser::padding;
}
std::string ResponseBuilder::error(ResponseBuilder::ErrorType error, const std::string &message)
{
	return "-ERR " + ResponseBuilder::errorToString(error) + " '" + message + "' " + CommandParser::padding;
}
std::string ResponseBuilder::sendValue(const std::string &value)
{
	return "$" + std::to_string(value.size()) + CommandParser::padding + value + CommandParser::padding;
}
std::string ResponseBuilder::sendArray(const std::vector<std::string> &messages)
{
	std::string res = "$" + std::to_string(messages.size()) + CommandParser::padding;

	for (const std::string &msg : messages)
	{
		res += "$" + std::to_string(msg.size()) + CommandParser::padding + msg + CommandParser::padding;
	}

	return res;
}