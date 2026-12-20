#include "auth.h"
#include "users.h"
#include "password.h"
#include <QHttpServer>
#include <QHttpServerRequest>
#include <QHttpServerResponse>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>
#include <QTimer>
#include <sodium.h>
#include <algorithm>
#include <chrono>
#include <deque>
#include <map>
#include <stdexcept>
#include <string>

using namespace std;
using namespace std::chrono;
using StatusCode = QHttpServerResponse::StatusCode;
using Clock = steady_clock;

const int maxSessions = 4096;
const int maxAttemptRecords = 4096;
const int maxAuthRequests = 60;
const int maxSourceRequests = 15;

struct Session
{
    int userId;
    Clock::time_point expiresAt;
};

struct LoginAttempts
{
    int failures = 0;
    int delaySeconds = 0;
    Clock::time_point blockedUntil;
    Clock::time_point lastFailure;
};

struct Credentials
{
    string login;
    string password;
};

struct AuthRequest
{
    string source;
    Clock::time_point time;
};

// ключ карты сессий — хеш токена, а не сам токен
static map<string, Session> sessions;
static map<string, LoginAttempts> attempts;
static deque<AuthRequest> authRequests;
static string dummyHash;

QHttpServerResponse jsonResponse(const QJsonObject &body, StatusCode status)
{
    QHttpServerResponse response(body, status);
    response.setHeader("Cache-Control", "no-store");
    return response;
}

static QHttpServerResponse retryResponse(int seconds)
{
    QHttpServerResponse response = jsonResponse({{"error", "try_later"}}, StatusCode::TooManyRequests);
    response.setHeader("Retry-After", QByteArray::number(seconds));
    return response;
}

bool readObject(const QHttpServerRequest &request, QJsonObject &object)
{
    QByteArray type = request.value("Content-Type").split(';').first();
    type = type.trimmed().toLower();
    if (request.body().size() > maxBodySize || type != "application/json")
    {
        return false;
    }

    QJsonParseError error;
    QJsonDocument document = QJsonDocument::fromJson(request.body(), &error);
    if (error.error != QJsonParseError::NoError || !document.isObject())
    {
        return false;
    }

    object = document.object();
    return true;
}

bool validText(const string &text, unsigned int maxLength)
{
    if (text.size() > maxLength || text.find('\0') != string::npos)
    {
        return false;
    }
    QString value = QString::fromStdString(text);
    return !value.trimmed().isEmpty();
}

static bool validLogin(const QString &login)
{
    if (!validText(login.toStdString(), 255) || login != login.trimmed())
    {
        return false;
    }
    for (QChar symbol : login)
    {
        if (symbol.category() == QChar::Other_Control)
        {
            return false;
        }
    }
    return true;
}

static bool readCredentials(const QHttpServerRequest &request, Credentials &data)
{
    QJsonObject object;
    if (!readObject(request, object) || !object.value("login").isString() || !object.value("password").isString())
    {
        return false;
    }

    QString login = object.value("login").toString();
    data.login = login.toStdString();
    data.password = object.value("password").toString().toStdString();

    return validText(data.login, 255) &&
           !data.password.empty() && data.password.size() <= 60000 && data.password.find('\0') == string::npos;
}

static QString newPasswordError(const string &password)
{
    if (password.size() > 4096 || password.find('\0') != string::npos)
    {
        return "invalid_input";
    }
    if (QString::fromStdString(password).toUcs4().size() < 8)
    {
        return "password_too_short";
    }
    return {};
}

static string randomToken()
{
    unsigned char bytes[32];
    char token[65];
    randombytes_buf(bytes, sizeof(bytes));
    sodium_bin2hex(token, sizeof(token), bytes, sizeof(bytes));
    sodium_memzero(bytes, sizeof(bytes));
    return token;
}

static string tokenHash(const string &token)
{
    unsigned char hash[crypto_hash_sha256_BYTES];
    crypto_hash_sha256(hash, reinterpret_cast<const unsigned char *>(token.data()), token.size());
    return string(reinterpret_cast<const char *>(hash), sizeof(hash));
}

static string requestTokenHash(const QHttpServerRequest &request)
{
    QByteArray header = request.value("Authorization");
    if (header.size() != 71 || header.left(7).toLower() != "bearer ")
    {
        return "";
    }

    string token = header.mid(7).toStdString();
    if (token.find_first_not_of("0123456789abcdef") != string::npos)
    {
        return "";
    }

    return tokenHash(token);
}

static void clearExpired()
{
    Clock::time_point now = Clock::now();

    for (map<string, Session>::iterator item = sessions.begin(); item != sessions.end();)
    {
        if (item->second.expiresAt <= now)
        {
            item = sessions.erase(item);
        }
        else
        {
            item++;
        }
    }

    for (map<string, LoginAttempts>::iterator item = attempts.begin(); item != attempts.end();)
    {
        if (now - item->second.lastFailure >= hours(1) && item->second.blockedUntil <= now)
        {
            item = attempts.erase(item);
        }
        else
        {
            item++;
        }
    }

    while (!authRequests.empty() && now - authRequests.front().time >= minutes(1))
    {
        authRequests.pop_front();
    }
}

static int authRetry(const QHttpServerRequest &request)
{
    Clock::time_point now = Clock::now();
    // берём адрес сокета, а не заголовок от клиента
    QHostAddress address = request.remoteAddress();
    bool ipv4 = false;
    quint32 ip = address.toIPv4Address(&ipv4);
    if (ipv4)
    {
        address = QHostAddress(ip);
    }
    string source = address.toString().toStdString();
    int sourceCount = 0;
    Clock::time_point firstRequest = now;
    for (const AuthRequest &entry : authRequests)
    {
        if (entry.source == source)
        {
            if (sourceCount == 0)
            {
                firstRequest = entry.time;
            }
            sourceCount++;
        }
    }
    if (sourceCount >= maxSourceRequests)
    {
        return max(1, static_cast<int>(ceil<seconds>(firstRequest + minutes(1) - now).count()));
    }
    if (authRequests.size() >= maxAuthRequests)
    {
        return max(1, static_cast<int>(ceil<seconds>(authRequests.front().time + minutes(1) - now).count()));
    }

    authRequests.push_back({source, now});
    return 0;
}

static int loginRetry(const string &login)
{
    map<string, LoginAttempts>::iterator item = attempts.find(login);
    if (item == attempts.end())
    {
        if (attempts.size() >= maxAttemptRecords)
        {
            return 60;
        }
        return 0;
    }

    Clock::time_point now = Clock::now();
    if (item->second.blockedUntil > now)
    {
        return static_cast<int>(ceil<seconds>(item->second.blockedUntil - now).count());
    }
    return 0;
}

static int recordFailure(const string &login)
{
    LoginAttempts &record = attempts[login];
    record.lastFailure = Clock::now();
    record.failures++;

    if (record.failures < 5)
    {
        return 0;
    }

    record.failures = 0;
    if (record.delaySeconds == 0)
    {
        record.delaySeconds = 30;
    }
    else
    {
        record.delaySeconds = min(record.delaySeconds * 2, 300);
    }

    record.blockedUntil = record.lastFailure + seconds(record.delaySeconds);
    return record.delaySeconds;
}

// неизвестный логин тоже требует одной проверки argon2id
static int checkPassword(PGconn *db, const Credentials &data)
{
    QueryResult result = runQuery(db, "SELECT id, password_hash FROM users WHERE login = $1", {data.login});

    if (PQntuples(result.get()) == 0)
    {
        verifyPassword(data.password, dummyHash);
        return 0;
    }

    string hash = PQgetvalue(result.get(), 0, 1);
    if (!verifyPassword(data.password, hash))
    {
        return 0;
    }

    return stoi(PQgetvalue(result.get(), 0, 0));
}

static QHttpServerResponse registerRequest(PGconn *db, const QHttpServerRequest &request)
{
    if (request.body().size() > maxBodySize)
    {
        return jsonResponse({{"error", "request_too_large"}}, StatusCode::PayloadTooLarge);
    }

    Credentials data;
    if (!readCredentials(request, data))
    {
        return jsonResponse({{"error", "invalid_input"}}, StatusCode::BadRequest);
    }
    if (!validLogin(QString::fromStdString(data.login)))
    {
        return jsonResponse({{"error", "invalid_input"}}, StatusCode::BadRequest);
    }

    QString error = newPasswordError(data.password);
    if (!error.isEmpty())
    {
        return jsonResponse({{"error", error}}, StatusCode::BadRequest);
    }

    clearExpired();
    int retry = authRetry(request);
    if (retry > 0)
    {
        return retryResponse(retry);
    }

    try
    {
        if (!ensureDatabase(db))
        {
            return jsonResponse({{"error", "service_unavailable"}}, StatusCode::ServiceUnavailable);
        }
        if (!registerUser(db, data.login, data.password))
        {
            return jsonResponse({{"error", "login_taken"}}, StatusCode::Conflict);
        }
    }
    catch (const exception &)
    {
        return jsonResponse({{"error", "service_unavailable"}}, StatusCode::ServiceUnavailable);
    }

    return jsonResponse({{"status", "ok"}});
}

static QHttpServerResponse loginRequest(PGconn *db, const QHttpServerRequest &request)
{
    if (request.body().size() > maxBodySize)
    {
        return jsonResponse({{"error", "request_too_large"}}, StatusCode::PayloadTooLarge);
    }

    Credentials data;
    if (!readCredentials(request, data))
    {
        return jsonResponse({{"error", "invalid_input"}}, StatusCode::BadRequest);
    }

    clearExpired();
    int retry = loginRetry(data.login);
    if (retry > 0)
    {
        return retryResponse(retry);
    }

    retry = authRetry(request);
    if (retry > 0)
    {
        return retryResponse(retry);
    }

    try
    {
        if (!ensureDatabase(db))
        {
            return jsonResponse({{"error", "service_unavailable"}}, StatusCode::ServiceUnavailable);
        }
        int userId = checkPassword(db, data);
        if (userId <= 0)
        {
            retry = recordFailure(data.login);
            if (retry > 0)
            {
                return retryResponse(retry);
            }
            return jsonResponse({{"error", "invalid_credentials"}}, StatusCode::Unauthorized);
        }

        attempts.erase(data.login);
        if (sessions.size() >= maxSessions)
        {
            return jsonResponse({{"error", "service_unavailable"}}, StatusCode::ServiceUnavailable);
        }

        string token = randomToken();
        string hash = tokenHash(token);
        while (sessions.count(hash) != 0)
        {
            token = randomToken();
            hash = tokenHash(token);
        }
        Session session;
        session.userId = userId;
        session.expiresAt = Clock::now() + hours(12);
        sessions.emplace(hash, session);
        return jsonResponse({{"token", QString::fromStdString(token)}, {"expiresIn", 43200}});
    }
    catch (const exception &)
    {
        return jsonResponse({{"error", "service_unavailable"}}, StatusCode::ServiceUnavailable);
    }
}

// проверка срока выполняется при каждом использовании токена
static int sessionUser(const string &hash)
{
    map<string, Session>::iterator item = sessions.find(hash);
    if (item == sessions.end())
    {
        return 0;
    }
    if (item->second.expiresAt <= Clock::now())
    {
        sessions.erase(item);
        return 0;
    }
    return item->second.userId;
}

static QHttpServerResponse logoutRequest(const QHttpServerRequest &request)
{
    if (request.body().size() > maxBodySize)
    {
        return jsonResponse({{"error", "request_too_large"}}, StatusCode::PayloadTooLarge);
    }

    string hash = requestTokenHash(request);
    if (sessionUser(hash) == 0)
    {
        return jsonResponse({{"error", "invalid_session"}}, StatusCode::Unauthorized);
    }

    sessions.erase(hash);
    return jsonResponse({{"status", "ok"}});
}

static QHttpServerResponse meRequest(PGconn *db, const QHttpServerRequest &request)
{
    if (request.body().size() > maxBodySize)
    {
        return jsonResponse({{"error", "request_too_large"}}, StatusCode::PayloadTooLarge);
    }

    string hash = requestTokenHash(request);
    int userId = sessionUser(hash);
    if (userId == 0)
    {
        return jsonResponse({{"error", "invalid_session"}}, StatusCode::Unauthorized);
    }

    try
    {
        if (!ensureDatabase(db))
        {
            return jsonResponse({{"error", "service_unavailable"}}, StatusCode::ServiceUnavailable);
        }
        QueryResult result = runQuery(db, "SELECT login FROM users WHERE id = $1", {to_string(userId)});
        if (PQntuples(result.get()) == 0)
        {
            sessions.erase(hash);
            return jsonResponse({{"error", "invalid_session"}}, StatusCode::Unauthorized);
        }
        return jsonResponse({{"login", QString::fromUtf8(PQgetvalue(result.get(), 0, 0))}});
    }
    catch (const exception &)
    {
        return jsonResponse({{"error", "service_unavailable"}}, StatusCode::ServiceUnavailable);
    }
}

int sessionUser(const QHttpServerRequest &request)
{
    return sessionUser(requestTokenHash(request));
}

static QHttpServerResponse accountRequest(PGconn *db, const QHttpServerRequest &request, const QString &action)
{
    if (request.body().size() > maxBodySize)
    {
        return jsonResponse({{"error", "request_too_large"}}, StatusCode::PayloadTooLarge);
    }

    int userId = sessionUser(request);
    if (userId == 0)
    {
        return jsonResponse({{"error", "invalid_session"}}, StatusCode::Unauthorized);
    }

    QJsonObject body;
    if (!readObject(request, body))
    {
        return jsonResponse({{"error", "invalid_input"}}, StatusCode::BadRequest);
    }

    try
    {
        if (action == "login")
        {
            if (!body.value("login").isString())
            {
                return jsonResponse({{"error", "invalid_input"}}, StatusCode::BadRequest);
            }
            QString login = body.value("login").toString();
            if (!validLogin(login))
            {
                return jsonResponse({{"error", "invalid_input"}}, StatusCode::BadRequest);
            }
            if (!ensureDatabase(db))
            {
                return jsonResponse({{"error", "service_unavailable"}}, StatusCode::ServiceUnavailable);
            }
            if (!changeLogin(db, userId, login.toStdString()))
            {
                return jsonResponse({{"error", "login_taken"}}, StatusCode::Conflict);
            }
            return jsonResponse({{"status", "ok"}});
        }

        string password = body.value("password").toString().toStdString();
        string newPassword = body.value("newPassword").toString().toStdString();
        if (!body.value("password").isString() || password.empty() ||
            password.size() > 60000 || password.find('\0') != string::npos)
        {
            return jsonResponse({{"error", "invalid_input"}}, StatusCode::BadRequest);
        }
        if (action == "password")
        {
            if (!body.value("newPassword").isString())
            {
                return jsonResponse({{"error", "invalid_input"}}, StatusCode::BadRequest);
            }
            QString error = newPasswordError(newPassword);
            if (!error.isEmpty())
            {
                return jsonResponse({{"error", error}}, StatusCode::BadRequest);
            }
        }

        clearExpired();
        // нулевой символ отделяет ключ от любого допустимого логина
        string key = string(1, '\0') + to_string(userId);
        int retry = loginRetry(key);
        if (retry > 0)
        {
            return retryResponse(retry);
        }
        retry = authRetry(request);
        if (retry > 0)
        {
            return retryResponse(retry);
        }
        if (!ensureDatabase(db))
        {
            return jsonResponse({{"error", "service_unavailable"}}, StatusCode::ServiceUnavailable);
        }
        bool changed = false;
        if (action == "password")
        {
            changed = changePassword(db, userId, password, newPassword);
        }
        else
        {
            changed = deleteUser(db, userId, password);
        }
        if (!changed)
        {
            retry = recordFailure(key);
            if (retry > 0)
            {
                return retryResponse(retry);
            }
            return jsonResponse({{"error", "wrong_password"}}, StatusCode::Forbidden);
        }
        attempts.erase(key);
        string currentHash = requestTokenHash(request);
        for (map<string, Session>::iterator item = sessions.begin(); item != sessions.end();)
        {
            if (item->second.userId == userId && (action == "delete" || item->first != currentHash))
            {
                item = sessions.erase(item);
            }
            else
            {
                item++;
            }
        }
        return jsonResponse({{"status", "ok"}});
    }
    catch (const exception &)
    {
        return jsonResponse({{"error", "service_unavailable"}}, StatusCode::ServiceUnavailable);
    }
}

bool addAuthRoutes(QHttpServer &server, PGconn *db)
{
    initHash();
    dummyHash = hashPassword(randomToken());

    bool registerAdded = server.route("/register", QHttpServerRequest::Method::Post, [db](const QHttpServerRequest &request)
                                      { return registerRequest(db, request); });

    bool loginAdded = server.route("/login", QHttpServerRequest::Method::Post, [db](const QHttpServerRequest &request)
                                   { return loginRequest(db, request); });

    bool logoutAdded = server.route("/logout", QHttpServerRequest::Method::Post, [](const QHttpServerRequest &request)
                                    { return logoutRequest(request); });

    bool meAdded = server.route("/me", QHttpServerRequest::Method::Get, [db](const QHttpServerRequest &request)
                                { return meRequest(db, request); });

    bool accountAdded = server.route("/account/<arg>", QHttpServerRequest::Method::Post, [db](const QString &action, const QHttpServerRequest &request)
                                     {
        if (action != "login" && action != "password" && action != "delete")
        {
            return jsonResponse({{"error", "not_found"}}, StatusCode::NotFound);
        }
        return accountRequest(db, request, action); });

    QTimer *cleanupTimer = new QTimer(&server);
    QObject::connect(cleanupTimer, &QTimer::timeout, &server, clearExpired);
    cleanupTimer->start(60000);

    return registerAdded && loginAdded && logoutAdded && meAdded && accountAdded;
}
