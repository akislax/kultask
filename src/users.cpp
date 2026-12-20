#include "users.h"
#include <QApplication>
#include <QEventLoop>
#include <QFile>
#include <QJsonDocument>
#include <QNetworkProxy>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProgressDialog>
#include <QSslCertificate>
#include <QSslSocket>
#include <QTimer>
#include <QScopedValueRollback>
#include <stdexcept>

using namespace std;

ServerConnection::ServerConnection()
{
    QString value = qEnvironmentVariable("KULTASK_SERVER", "https://217.71.129.139:6706");
    address = QUrl(value, QUrl::StrictMode);
    if (!address.isValid() || address.scheme() != "https" || address.host().isEmpty() ||
        address.port(443) < 1 || address.port(443) > 65535 || !address.userInfo().isEmpty() ||
        address.hasQuery() || address.hasFragment() || (!address.path().isEmpty() && address.path() != "/"))
    {
        throw runtime_error("Укажите KULTASK_SERVER в виде https://адрес:порт");
    }
    if (!QSslSocket::supportsSsl())
    {
        throw runtime_error("Поддержка TLS недоступна");
    }

    QFile caFile(":/resources/ca.crt");
    if (!caFile.open(QIODevice::ReadOnly))
    {
        throw runtime_error("Не удалось открыть сертификат центра сертификации");
    }
    QList<QSslCertificate> certificates = QSslCertificate::fromData(caFile.readAll(), QSsl::Pem);
    if (certificates.isEmpty())
    {
        throw runtime_error("Не удалось загрузить сертификат центра сертификации");
    }

    tlsConfiguration = QSslConfiguration::defaultConfiguration();
    tlsConfiguration.setCaCertificates(certificates);
    tlsConfiguration.setProtocol(QSsl::TlsV1_2OrLater);
    tlsConfiguration.setPeerVerifyMode(QSslSocket::VerifyPeer);
    network.setProxy(QNetworkProxy::NoProxy);
}

QJsonObject ServerConnection::request(const QString &path, const QJsonObject &body, bool post)
{
    if (requestActive)
    {
        throw runtime_error("Дождитесь завершения текущего запроса");
    }
    QScopedValueRollback<bool> active(requestActive, true);
    bool mutation = post && path != "/tasks/get" && path != "/login";
    QUrl url = address;
    url.setPath(path);
    QNetworkRequest query(url);
    query.setSslConfiguration(tlsConfiguration);
    query.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    query.setRawHeader("Accept", "application/json");
    query.setRawHeader("Cache-Control", "no-store");
    if (mutation)
    {
        // не переиспользуем старое соединение для изменяющего запроса
        network.clearConnectionCache();
        query.setAttribute(QNetworkRequest::Http2AllowedAttribute, false);
        query.setRawHeader("Connection", "close");
    }
    if (!token.isEmpty())
    {
        query.setRawHeader("Authorization", "Bearer " + token);
    }

    QNetworkReply *reply;
    if (post)
    {
        query.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
        QByteArray data = QJsonDocument(body).toJson(QJsonDocument::Compact);
        if (data.size() > 65536)
        {
            throw runtime_error("Слишком большой запрос");
        }
        reply = network.post(query, data);
    }
    else
    {
        reply = network.get(query);
    }

    // сеть работает через события qt; окно продолжает перерисовываться
    QEventLoop loop;
    QTimer timer;
    timer.setSingleShot(true);
    QProgressDialog progress("Связь с сервером…", "Отмена", 0, 0, QApplication::activeWindow());
    progress.setWindowTitle("Kultask");
    progress.setWindowModality(Qt::ApplicationModal);
    progress.setMinimumDuration(0);
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    QObject::connect(&timer, &QTimer::timeout, reply, &QNetworkReply::abort);
    QObject::connect(&progress, &QProgressDialog::canceled, reply, &QNetworkReply::abort);
    timer.start(8000);
    if (!reply->isFinished())
    {
        progress.show();
        loop.exec();
    }
    timer.stop();
    progress.hide();

    int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    QNetworkReply::NetworkError networkError = reply->error();
    QByteArray data;
    if (reply->isOpen())
    {
        data = reply->readAll();
    }
    QByteArray retry = reply->rawHeader("Retry-After");
    reply->deleteLater();

    if (networkError == QNetworkReply::OperationCanceledError)
    {
        throw runtime_error("Запрос прерван или истекло время ожидания. Обновите список перед повтором операции");
    }
    if (networkError == QNetworkReply::SslHandshakeFailedError)
    {
        throw runtime_error("Не удалось установить защищённое соединение. Проверьте сертификат сервера и системное время");
    }
    if (status == 0)
    {
        if (mutation)
        {
            throw runtime_error("Нет связи с сервером. Результат операции неизвестен. Проверьте данные перед повтором");
        }
        throw runtime_error("Нет связи с HTTPS-сервером. Попробуйте снова");
    }
    if (status >= 300 && status < 400)
    {
        throw runtime_error("Перенаправление сервером запрещено");
    }

    QJsonParseError parseError;
    QJsonDocument document = QJsonDocument::fromJson(data, &parseError);
    QJsonObject result = document.object();
    QString error = result.value("error").toString();
    if (status == 401 && !token.isEmpty())
    {
        token.clear();
        throw runtime_error("Сессия истекла. Войдите в учётную запись снова");
    }
    if (status == 429)
    {
        int seconds = retry.toInt();
        if (seconds <= 0)
        {
            seconds = 60;
        }
        QString message = "Слишком много попыток. Повторите через " + QString::number(seconds) + " с";
        throw runtime_error(message.toStdString());
    }
    if (status == 503)
    {
        if (mutation)
        {
            throw runtime_error("Сервер или база данных временно недоступны. Проверьте данные перед повтором");
        }
        throw runtime_error("Сервер или база данных временно недоступны");
    }
    if (status != 200)
    {
        if (error == "invalid_credentials")
        {
            throw runtime_error("Неверный логин или пароль");
        }
        if (error == "wrong_password")
        {
            throw runtime_error("Неверный текущий пароль");
        }
        if (error == "login_taken")
        {
            throw runtime_error("Логин уже занят");
        }
        if (error == "password_too_short")
        {
            throw runtime_error("Пароль должен содержать не менее 8 символов");
        }
        if (status == 404)
        {
            throw out_of_range("Задача или категория не найдена");
        }
        if (status == 400 && result.value("message").isString())
        {
            throw runtime_error(result.value("message").toString().toStdString());
        }
        if (status == 400 || status == 413)
        {
            throw runtime_error("Проверьте введённые данные");
        }
        throw runtime_error("Не удалось выполнить запрос");
    }
    if (networkError != QNetworkReply::NoError || parseError.error != QJsonParseError::NoError || !document.isObject())
    {
        if (mutation)
        {
            throw runtime_error("Ответ сервера некорректен. Результат операции неизвестен. Проверьте данные перед повтором");
        }
        throw runtime_error("Получен некорректный ответ сервера");
    }
    return result;
}

bool ServerConnection::hasSession() const
{
    return !token.isEmpty();
}

string ServerConnection::currentLogin()
{
    QJsonObject result = request("/me", {}, false);
    if (!result.value("login").isString())
    {
        throw runtime_error("Получены некорректные данные учётной записи");
    }
    return result.value("login").toString().toStdString();
}

void ServerConnection::registerUser(const string &login, const string &password)
{
    request("/register", {{"login", QString::fromStdString(login)}, {"password", QString::fromStdString(password)}});
}

void ServerConnection::loginUser(const string &login, const string &password)
{
    QJsonObject result = request("/login", {{"login", QString::fromStdString(login)}, {"password", QString::fromStdString(password)}});
    QByteArray received = result.value("token").toString().toLatin1();
    if (received.size() != 64)
    {
        throw runtime_error("Получен некорректный ответ сервера");
    }
    for (char symbol : received)
    {
        if (!((symbol >= '0' && symbol <= '9') || (symbol >= 'a' && symbol <= 'f')))
        {
            throw runtime_error("Получен некорректный ответ сервера");
        }
    }
    token = received;
}

void ServerConnection::logout()
{
    if (hasSession())
    {
        request("/logout");
        token.clear();
    }
}

void ServerConnection::changeLogin(const string &newLogin)
{
    request("/account/login", {{"login", QString::fromStdString(newLogin)}});
}

void ServerConnection::changePassword(const string &password, const string &newPassword)
{
    request("/account/password", {{"password", QString::fromStdString(password)}, {"newPassword", QString::fromStdString(newPassword)}});
}

void ServerConnection::deleteUser(const string &password)
{
    request("/account/delete", {{"password", QString::fromStdString(password)}});
    token.clear();
}
