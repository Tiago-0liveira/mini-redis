#include "command_executor.hpp"
#include "command.hpp"
#include "response_builder.hpp"

std::string execute_command(const Command &cmd, Store &store)
{
	switch (cmd.type)
	{
		case CommandType::SET:
			store.set(cmd.key, cmd.val);
			return ResponseBuilder::ok();
			break;
		case CommandType::GET: {
			auto val = store.get(cmd.key);
			if (!val) return ResponseBuilder::error(ResponseBuilder::ErrorType::InvalidKey, "Could not find key");
			return ResponseBuilder::sendValue(val.value());
		}
		case CommandType::DEL:
			store.del(cmd.key);
			return ResponseBuilder::ok();
	}
	return "";
}