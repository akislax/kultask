#include "users.h"
#include "password.h"
#include <stdexcept>

using namespace std;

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

    PGresult *rawResult = nullptr;
    if (values.empty())
    {
        rawResult = PQexec(db, sql.c_str());
    }
    else
    {
        rawResult = PQexecParams(db, sql.c_str(), static_cast<int>(values.size()), nullptr, values.data(), nullptr, nullptr, 0);
    }
    QueryResult result(rawResult, PQclear);
    if (!result || PQresultStatus(result.get()) != expected)
    {
        if (PQstatus(db) != CONNECTION_OK)
        {
            throw runtime_error("База данных недоступна");
        }
        if (result)
        {
            const char *code = PQresultErrorField(result.get(), PG_DIAG_SQLSTATE);
            if (code && string(code) == "23505")
            {
                throw runtime_error("Логин уже занят");
            }
        }
        throw runtime_error("Не удалось выполнить операцию с базой данных");
    }
    return result;
}

bool validText(const string &text, unsigned int maxLength)
{
    if (text.size() > maxLength || text.find('\0') != string::npos)
    {
        return false;
    }
    return text.find_first_not_of(" \t\r\n\f\v") != string::npos;
}

static void checkLogin(const string &login)
{
    if (login.size() > 255)
    {
        throw runtime_error("Слишком длинный логин");
    }
    if (!validText(login, 255))
    {
        throw runtime_error("Введите логин");
    }
}

void registerUser(PGconn *db, const string &login, const string &password)
{
    checkLogin(login);
    if (password.empty())
    {
        throw runtime_error("Введите пароль");
    }

    string hash = hashPassword(password);
    runQuery(db, "INSERT INTO users (login, password_hash) VALUES ($1, $2)", {login, hash}, PGRES_COMMAND_OK);
}

int loginUser(PGconn *db, const string &login, const string &password)
{
    if (login.empty() || password.empty())
    {
        return 0;
    }

    QueryResult result = runQuery(db, "SELECT id, password_hash FROM users WHERE login = $1", {login});
    if (PQntuples(result.get()) == 0)
    {
        return 0;
    }

    string hash = PQgetvalue(result.get(), 0, 1);
    if (!verifyPassword(password, hash))
    {
        return 0;
    }
    return stoi(PQgetvalue(result.get(), 0, 0));
}

static User findUser(PGconn *db, int userId)
{
    QueryResult result = runQuery(db, "SELECT id, login, password_hash FROM users WHERE id = $1", {to_string(userId)});
    if (PQntuples(result.get()) == 0)
    {
        throw runtime_error("Учётная запись не найдена");
    }

    User user;
    user.id = stoi(PQgetvalue(result.get(), 0, 0));
    user.login = PQgetvalue(result.get(), 0, 1);
    user.passwordHash = PQgetvalue(result.get(), 0, 2);
    return user;
}

void changeLogin(PGconn *db, int userId, const string &newLogin)
{
    checkLogin(newLogin);
    QueryResult result = runQuery(db, "UPDATE users SET login = $1 WHERE id = $2 RETURNING id", {newLogin, to_string(userId)});
    if (PQntuples(result.get()) == 0)
    {
        throw runtime_error("Учётная запись не найдена");
    }
}

void changePassword(PGconn *db, int userId, const string &password, const string &newPassword)
{
    if (password.empty() || newPassword.empty())
    {
        throw runtime_error("Введите текущий и новый пароли");
    }
    User user = findUser(db, userId);
    if (!verifyPassword(password, user.passwordHash))
    {
        throw runtime_error("Неверный текущий пароль");
    }

    string hash = hashPassword(newPassword);
    QueryResult result = runQuery(db, "UPDATE users SET password_hash = $1 WHERE id = $2 AND password_hash = $3 RETURNING id", {hash, to_string(userId), user.passwordHash});
    if (PQntuples(result.get()) == 0)
    {
        throw runtime_error("Учётная запись была изменена. Повторите вход");
    }
}

void deleteUser(PGconn *db, int userId, const string &password)
{
    User user = findUser(db, userId);
    if (!verifyPassword(password, user.passwordHash))
    {
        throw runtime_error("Неверный текущий пароль");
    }

    // связанные задачи удаляются каскадно в той же операции
    QueryResult result = runQuery(db, "DELETE FROM users WHERE id = $1 AND password_hash = $2 RETURNING id", {to_string(userId), user.passwordHash});
    if (PQntuples(result.get()) == 0)
    {
        throw runtime_error("Учётная запись была изменена. Повторите вход");
    }
}
