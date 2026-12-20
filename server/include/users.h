#pragma once
#include <libpq-fe.h>
#include <string>
#include <vector>

// освобождает результат sql-запроса при выходе из функции
class QueryResult
{
    PGresult *result;

public:
    explicit QueryResult(PGresult *queryResult);
    ~QueryResult();
    QueryResult(const QueryResult &) = delete;
    QueryResult &operator=(const QueryResult &) = delete;
    PGresult *get() const;
};

bool ensureDatabase(PGconn *db);
QueryResult runQuery(PGconn *db, const std::string &sql, const std::vector<std::string> &params = {}, ExecStatusType expected = PGRES_TUPLES_OK);
bool registerUser(PGconn *db, const std::string &login, const std::string &password);
bool changeLogin(PGconn *db, int userId, const std::string &newLogin);
bool changePassword(PGconn *db, int userId, const std::string &password, const std::string &newPassword);
bool deleteUser(PGconn *db, int userId, const std::string &password);
