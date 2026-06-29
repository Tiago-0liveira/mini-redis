#ifndef COMMAND_EXECUTOR_HPP
#define COMMAND_EXECUTOR_HPP

#include "command.hpp"
#include "store.hpp"

std::string execute_command(const Command &cmd, Store &store);

#endif