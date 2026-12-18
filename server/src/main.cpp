#include "auth.h"
#include "tasks.h"
#include "users.h"
#include <QCoreApplication>
#include <QHostAddress>
#include <QHttpServer>
#include <QHttpServerRequest>
#include <QHttpServerResponse>
#include <QTimer>
#include <QDateTime>
#include <QFile>
#include <QSslCertificate>
#include <QSslConfiguration>
#include <QSslKey>
#include <QSslSocket>
#ifdef KULTASK_NEW_HTTP_API
#include <QSslServer>
#endif
#include <QLoggingCategory>
#include <QByteArray>
#include <libpq-fe.h>
#include <csignal>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <exception>

static volatile std::sig_atomic_t stopRequested = 0;

static void requestStop(int)
{
    stopRequested = 1;
}

static void filterHttpLogs(QLoggingCategory *category)
{
    // qt 6.4 может писать заголовок authorization в журнал
    if (QByteArray(category->categoryName()).startsWith("qt.httpserver"))
    {
        category->setEnabled(QtDebugMsg, false);
        category->setEnabled(QtInfoMsg, false);
        category->setEnabled(QtWarningMsg, false);
        category->setEnabled(QtCriticalMsg, false);
    }
}

static void ignoreDatabaseNotice(void *, const char *)
{
}

static bool checkDatabase(PGconn *db)
{
    if (PQstatus(db) != CONNECTION_OK)
    {
        return false;
    }

    PGresult *result = PQexec(db, "SELECT 1");
    if (!result)
    {
        return false;
    }

    bool available = PQresultStatus(result) == PGRES_TUPLES_OK;
    PQclear(result);
    return available;
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QLoggingCategory::installFilter(filterHttpLogs);

    bool validPort = false;
    int port = qEnvironmentVariableIntValue("KULTASK_PORT", &validPort);
    if (!qEnvironmentVariableIsSet("KULTASK_PORT"))
    {
        port = 8443;
    }
    else if (!validPort || port < 1 || port > 65535)
    {
        std::cerr << "Некорректный порт HTTPS-сервера" << std::endl;
        return 1;
    }

    QHostAddress bindAddress;
    if (!bindAddress.setAddress(qEnvironmentVariable("KULTASK_BIND_ADDRESS", "172.17.21.109")))
    {
        std::cerr << "Некорректный IP-адрес HTTPS-сервера" << std::endl;
        return 1;
    }
    if (!QSslSocket::supportsSsl())
    {
        std::cerr << "Поддержка TLS недоступна" << std::endl;
        return 1;
    }

    QString certPath = qEnvironmentVariable("KULTASK_TLS_CERT", "/home/maki/kultask-tls/server.crt");
    QString keyPath = qEnvironmentVariable("KULTASK_TLS_KEY", "/home/maki/kultask-tls/server.key");
    QFile certFile(certPath);
    QFile keyFile(keyPath);
    if (!certFile.open(QIODevice::ReadOnly))
    {
        std::cerr << "Не удалось открыть TLS-сертификат" << std::endl;
        return 1;
    }
    if (!keyFile.open(QIODevice::ReadOnly))
    {
        std::cerr << "Не удалось открыть закрытый TLS-ключ" << std::endl;
        return 1;
    }

    QList<QSslCertificate> certificates = QSslCertificate::fromData(certFile.readAll(), QSsl::Pem);
    certFile.close();
    if (certificates.isEmpty())
    {
        std::cerr << "Не удалось загрузить TLS-сертификат" << std::endl;
        return 1;
    }
    QDateTime now = QDateTime::currentDateTimeUtc();
    for (const QSslCertificate &certificate : certificates)
    {
        if (certificate.effectiveDate() > now || certificate.expiryDate() <= now)
        {
            std::cerr << "TLS-сертификат ещё не действует или просрочен" << std::endl;
            return 1;
        }
    }

    QByteArray keyData = keyFile.readAll();
    keyFile.close();
    QSslKey privateKey(keyData, QSsl::Rsa, QSsl::Pem, QSsl::PrivateKey);
    if (privateKey.isNull())
    {
        privateKey = QSslKey(keyData, QSsl::Ec, QSsl::Pem, QSsl::PrivateKey);
    }
    keyData.fill('\0');
    if (privateKey.isNull())
    {
        std::cerr << "Не удалось загрузить закрытый TLS-ключ" << std::endl;
        return 1;
    }
    QSslKey publicKey = certificates.first().publicKey();
    if (publicKey.algorithm() != privateKey.algorithm() || publicKey.length() != privateKey.length())
    {
        std::cerr << "TLS-сертификат не соответствует типу закрытого ключа" << std::endl;
        return 1;
    }

    QSslConfiguration tlsConfiguration = QSslConfiguration::defaultConfiguration();
    tlsConfiguration.setLocalCertificateChain(certificates);
    tlsConfiguration.setPrivateKey(privateKey);
    tlsConfiguration.setProtocol(QSsl::TlsV1_2OrLater);

    // по умолчанию kultask, для испытаний можно задать PGDATABASE
    const char *databaseName = std::getenv("PGDATABASE");
    if (!databaseName || !*databaseName)
    {
        databaseName = "kultask";
    }
    const char *keys[] = {"dbname", "connect_timeout", nullptr};
    const char *values[] = {databaseName, "5", nullptr};

    // соединение закрывается автоматически при выходе
    std::unique_ptr<PGconn, decltype(&PQfinish)> db(PQconnectdbParams(keys, values, 0), PQfinish);
    if (!db || !checkDatabase(db.get()) || PQsetClientEncoding(db.get(), "UTF8") != 0)
    {
        std::cerr << "Не удалось подключиться к базе данных Kultask" << std::endl;
        return 1;
    }

    PQsetNoticeProcessor(db.get(), ignoreDatabaseNotice, nullptr);

    try
    {
        QueryResult role = runQuery(db.get(), "SHOW is_superuser");
        if (std::string(PQgetvalue(role.get(), 0, 0)) == "on")
        {
            std::cerr << "Используйте обычную роль PostgreSQL" << std::endl;
            return 1;
        }
        runQuery(db.get(), "SET statement_timeout = '5s'", {}, PGRES_COMMAND_OK);
        runQuery(db.get(), "SELECT id, login, password_hash FROM users LIMIT 0");
        runQuery(db.get(), "SELECT id, user_id, title, description, category, tags, priority, date, time, done, repeat FROM tasks LIMIT 0");
    }
    catch (const std::exception &)
    {
        std::cerr << "Не удалось проверить базу данных Kultask" << std::endl;
        return 1;
    }

    QHttpServer server;
    bool routeAdded = server.route("/health", QHttpServerRequest::Method::Get, [&db](const QHttpServerRequest &request)
    {
        if (request.body().size() > maxBodySize)
        {
            return QHttpServerResponse("text/plain", "request too large", QHttpServerResponse::StatusCode::PayloadTooLarge);
        }

        if (checkDatabase(db.get()))
        {
            return QHttpServerResponse("text/plain", "ok", QHttpServerResponse::StatusCode::Ok);
        }
        return QHttpServerResponse("text/plain", "database unavailable", QHttpServerResponse::StatusCode::ServiceUnavailable);
    });

    if (!routeAdded)
    {
        std::cerr << "Не удалось создать маршрут /health" << std::endl;
        return 1;
    }

    try
    {
        if (!addAuthRoutes(server, db.get()) || !addTaskRoutes(server, db.get()))
        {
            std::cerr << "Не удалось создать маршруты сервера" << std::endl;
            return 1;
        }
    }
    catch (const std::exception &)
    {
        std::cerr << "Не удалось настроить авторизацию" << std::endl;
        return 1;
    }

#ifdef KULTASK_NEW_HTTP_API
    QSslServer *listener = new QSslServer(&server);
    listener->setSslConfiguration(tlsConfiguration);
    if (!listener->listen(bindAddress, port) || !server.bind(listener))
#else
    server.sslSetup(tlsConfiguration);
    if (server.listen(bindAddress, port) == 0)
#endif
    {
        std::cerr << "Не удалось запустить HTTPS-сервер на указанном IP-адресе и порту" << std::endl;
        return 1;
    }

    // обработчик сигнала только устанавливает флаг завершения
    if (std::signal(SIGINT, requestStop) == SIG_ERR || std::signal(SIGTERM, requestStop) == SIG_ERR)
    {
        std::cerr << "Не удалось настроить завершение сервера" << std::endl;
        return 1;
    }

    QTimer stopTimer;
    QObject::connect(&stopTimer, &QTimer::timeout, &app, [&app]
    {
        if (stopRequested)
        {
            app.quit();
        }
    });
    stopTimer.start(100);

    std::cout << "Соединение с PostgreSQL установлено" << std::endl;
    std::cout << "HTTPS-сервер запущен: " << bindAddress.toString().toStdString() << ":" << port << std::endl;
    int exitCode = app.exec();
    std::cout << "HTTPS-сервер завершил работу" << std::endl;
    return exitCode;
}
