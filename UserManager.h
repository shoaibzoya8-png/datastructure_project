#pragma once
#include <string>
#include <unordered_map>

class UserManager {
    // DSA: Hash Table for O(1) user lookup
    std::unordered_map<std::string, std::string> users; 
public:
    void signup(std::string email, std::string pass) {
        users[email] = pass;
    }
    bool login(std::string email, std::string pass) {
        return users.count(email) && users[email] == pass;
    }
};