#pragma once
#include <QDialog>
#include <QLineEdit>

class LoginForm : public QDialog
{
    const QString usersFile;
    bool registration;
    QLineEdit login, password;

public:
    int userId = 0;
    QString loginName;

    LoginForm(QWidget *parent, bool isRegistration, const QString &fileName);

private:
    void submitForm();
    void openRegistration();
};

void showLogin(const QString &dataDir);
