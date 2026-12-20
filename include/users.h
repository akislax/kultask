#pragma once
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QSslConfiguration>
#include <QUrl>
#include <string>

class ServerConnection
{
    QNetworkAccessManager network;
    QUrl address;
    QSslConfiguration tlsConfiguration;
    QByteArray token;
    bool requestActive = false;

public:
    ServerConnection();
    QJsonObject request(const QString &path, const QJsonObject &body = {}, bool post = true);
    bool hasSession() const;
    std::string currentLogin();
    void registerUser(const std::string &login, const std::string &password);
    void loginUser(const std::string &login, const std::string &password);
    void logout();
    void changeLogin(const std::string &newLogin);
    void changePassword(const std::string &password, const std::string &newPassword);
    void deleteUser(const std::string &password);
};
