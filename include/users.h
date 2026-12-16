#pragma once
#include <QString>
#include <string>

class User
{
public:
    int id = 0; // id учётной записи
    std::string login;
    std::string passwordHash;
};

void registerUser(const QString &fileName, const std::string &login, const std::string &password);
int loginUser(const QString &fileName, const std::string &login, const std::string &password);
void changeLogin(const QString &fileName, int userId, const std::string &newLogin);
void changePassword(const QString &fileName, int userId, const std::string &password, const std::string &newPassword);
void deleteUser(const QString &usersFile, const QString &tasksFile, const QString &completedFile, int userId, const std::string &password);
bool hasPendingUserDeletion(const QString &dataPath);
void recoverUserDeletion(const QString &dataPath);
