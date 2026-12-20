#pragma once
#include <QDialog>
#include <QLineEdit>
class ServerConnection;

class LoginForm : public QDialog
{
    ServerConnection *server;
    bool registration;
    QLineEdit login, password;

public:
    QString loginName;

    LoginForm(QWidget *parent, bool isRegistration, ServerConnection *connection);

private:
    void submitForm();
    void openRegistration();
};

void showLogin(ServerConnection *server);
