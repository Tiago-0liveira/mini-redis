#include "store.hpp"

void Store::set(std::string key, std::string val)
{
	this->storage[key] = val;
}
std::optional<std::string> Store::get(const std::string &key) const
{
	auto it = this->storage.find(key);
	if (it != this->storage.end()) return it->second;

	return std::nullopt;
}
void Store::del(const std::string &key)
{
	this->storage.erase(key);
} 