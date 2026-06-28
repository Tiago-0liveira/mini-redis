#ifndef COMMAND_PARSER
#define COMMAND_PARSER

#include <string>
#include <vector>
#include <optional>

class CommandParser
{
public:
	CommandParser(const std::string& string);

	void clear();
	
	inline bool advance_padding(const std::string& string);
	inline std::optional<std::string> extract_string(const std::string& string, size_t size);
	inline int extract_words_number(const std::string& string);
	inline size_t extract_number(const std::string& string, size_t start_index);

	static const std::string padding;

	const std::vector<std::string>& get_parsed_arguments() const;
private:

	size_t index = 0;
	std::vector<std::string> parsed_arguments;
};

#endif