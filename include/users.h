#pragma once
#include <libpq-fe.h>
#include <memory>
#include <string>
#include <vector>

class User
{
public:
    int id = 0;
    std::string login;
    std::string passwordHash;
};

// результат запроса освобождается автоматически через PQclear
using QueryResult = std::unique_ptr<PGresult, decltype(&PQclear)>;

QueryResult runQuery(PGconn *db, const std::string &sql, const std::vector<std::string> &params = {}, ExecStatusType expected = PGRES_TUPLES_OK);
bool validText(const std::string &text, unsigned int maxLength);
void registerUser(PGconn *db, const std::string &login, const std::string &password);
int loginUser(PGconn *db, const std::string &login, const std::string &password);
void changeLogin(PGconn *db, int userId, const std::string &newLogin);
void changePassword(PGconn *db, int userId, const std::string &password, const std::string &newPassword);
void deleteUser(PGconn *db, int userId, const std::string &password);
