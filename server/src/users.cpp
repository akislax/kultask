#include "users.h"
#include "password.h"
#include <stdexcept>

using namespace std;

QueryResult::QueryResult(PGresult *queryResult)
    : result(queryResult)
{
}

QueryResult::~QueryResult()
{
    PQclear(result);
}

PGresult *QueryResult::get() const
{
    return result;
}

QueryResult runQuery(PGconn *db, const string &sql, const vector<string> &params, ExecStatusType expected)
{
    if (!db || PQstatus(db) != CONNECTION_OK)
    {
        throw runtime_error("База данных недоступна");
    }

    vector<const char *> values;
    for (const string &param : params)
    {
        if (param.find('\0') != string::npos)
        {
            throw runtime_error("Недопустимый символ в данных");
        }
        values.push_back(param.c_str());
    }

    PGresult *result = PQexecParams(db, sql.c_str(), static_cast<int>(values.size()), nullptr, values.data(), nullptr, nullptr, 0);
    if (!result || PQresultStatus(result) != expected)
    {
        PQclear(result);
        throw runtime_error("Не удалось выполнить операцию с базой данных");
    }
    return QueryResult(result);
}

static void ignoreDatabaseNotice(void *, const char *)
{
}

bool ensureDatabase(PGconn *db)
{
    // одна связь с бд на сервере; переподключаемся только до новой операции
    static bool ready = false;
    if (!db)
    {
        return false;
    }
    if (ready && PQstatus(db) == CONNECTION_OK)
    {
        QueryResult result(PQexec(db, "SELECT 1"));
        if (result.get() && PQresultStatus(result.get()) == PGRES_TUPLES_OK)
        {
            return true;
        }
    }

    if (ready || PQstatus(db) != CONNECTION_OK)
    {
        ready = false;
        PQreset(db);
    }
    if (PQstatus(db) != CONNECTION_OK)
    {
        return false;
    }

    PQsetNoticeProcessor(db, ignoreDatabaseNotice, nullptr);
    if (PQsetClientEncoding(db, "UTF8") != 0)
    {
        return false;
    }
    try
    {
        runQuery(db, "SET statement_timeout = '5s'", {}, PGRES_COMMAND_OK);
        QueryResult role = runQuery(db, "SHOW is_superuser");
        if (string(PQgetvalue(role.get(), 0, 0)) != "off")
        {
            return false;
        }
        runQuery(db, "SELECT id, login, password_hash FROM users LIMIT 0");
        runQuery(db, "SELECT id, user_id, title, description, category, tags, priority, date, time, done, repeat FROM tasks LIMIT 0");
        ready = true;
        return true;
    }
    catch (const exception &)
    {
        return false;
    }
}

bool registerUser(PGconn *db, const string &login, const string &password)
{
    string hash = hashPassword(password);
    QueryResult result = runQuery(db,
        "INSERT INTO users (login, password_hash) VALUES ($1, $2) ON CONFLICT (login) DO NOTHING RETURNING id", {login, hash});
    return PQntuples(result.get()) != 0;
}

static string getPasswordHash(PGconn *db, int userId)
{
    QueryResult result = runQuery(db, "SELECT password_hash FROM users WHERE id = $1", {to_string(userId)});
    if (PQntuples(result.get()) == 0)
    {
        throw runtime_error("Учётная запись не найдена");
    }
    return PQgetvalue(result.get(), 0, 0);
}

bool changeLogin(PGconn *db, int userId, const string &newLogin)
{
    QueryResult result = runQuery(db,
        "UPDATE users SET login = $1 WHERE id = $2 AND NOT EXISTS "
        "(SELECT 1 FROM users WHERE login = $1 AND id <> $2) RETURNING id", {newLogin, to_string(userId)});
    return PQntuples(result.get()) != 0;
}

bool changePassword(PGconn *db, int userId, const string &password, const string &newPassword)
{
    string oldHash = getPasswordHash(db, userId);
    if (!verifyPassword(password, oldHash))
    {
        return false;
    }

    string hash = hashPassword(newPassword);
    QueryResult result = runQuery(db, "UPDATE users SET password_hash = $1 WHERE id = $2 AND password_hash = $3 RETURNING id", {hash, to_string(userId), oldHash});
    if (PQntuples(result.get()) == 0)
    {
        throw runtime_error("Учётная запись была изменена. Повторите вход");
    }
    return true;
}

bool deleteUser(PGconn *db, int userId, const string &password)
{
    string hash = getPasswordHash(db, userId);
    if (!verifyPassword(password, hash))
    {
        return false;
    }

    // связанные задачи удаляются каскадно
    QueryResult result = runQuery(db, "DELETE FROM users WHERE id = $1 AND password_hash = $2 RETURNING id", {to_string(userId), hash});
    if (PQntuples(result.get()) == 0)
    {
        throw runtime_error("Учётная запись была изменена. Повторите вход");
    }
    return true;
}
