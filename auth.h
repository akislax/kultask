#pragma once
#include <string>

class User
{
public:
    int id;
    std::string login;
    std::string password_hash;
    std::string salt;
};

bool loginExists(const std::string &login);
void registerUser(const std::string &login, const std::string &password);
int loginUser(const std::string &login, const std::string &password);
std::string readPassword();
