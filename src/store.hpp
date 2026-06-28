#ifndef STORE_HPP
#define STORE_HPP

#include <optional>
#include <string>
#include <unordered_map>

class Store
{
public:
    Store() {}

    void set(std::string key, std::string val);
    std::optional<std::string> get(const std::string &key) const;
    void del(const std::string &key);
    
private:
	std::unordered_map<std::string, std::string> storage;
};

#endif