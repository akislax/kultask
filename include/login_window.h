#pragma once
#include <QDialog>
#include <QLineEdit>
#include <libpq-fe.h>

class LoginForm : public QDialog
{
    PGconn *db;
    bool registration;
    QLineEdit login, password;

public:
    int userId = 0;
    QString loginName;

    LoginForm(QWidget *parent, bool isRegistration, PGconn *connection);

private:
    void submitForm();
    void openRegistration();
};

void showLogin(PGconn *db);
