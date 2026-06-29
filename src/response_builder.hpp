#ifndef RESPONSE_BUILDER_HPP
#define RESPONSE_BUILDER_HPP

#include <string>
#include <vector>

class ResponseBuilder
{
public:
	enum ErrorType
	{
		UnknownCommand,
		InvalidKey,
	};

	static std::string errorToString(ErrorType error)
	{
		switch (error) {
			case UnknownCommand: return "unknown command";
			case InvalidKey: return "invalid key";
		}
		return "";
	};
	
	static std::string ok();
	static std::string error(ErrorType error, const std::string &message);
	static std::string sendValue(const std::string &value);
	static std::string sendArray(const std::vector<std::string> &messages);
};


#endif
