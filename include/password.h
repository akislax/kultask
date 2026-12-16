#pragma once
#include <string>

void initHash();
std::string hashPassword(const std::string &password);
bool verifyPassword(const std::string &password, const std::string &hash);
