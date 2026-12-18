#include "login_window.h"
#include "tasks_window.h"
#include "users.h"
#include "theme.h"
#include <QEventLoop>
#include <QFont>
#include <QFrame>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <exception>

using namespace std;

LoginForm::LoginForm(QWidget *parent, bool isRegistration, PGconn *connection)
    : QDialog(parent, parent ? Qt::WindowFlags() : mainWindowFlags), db(connection), registration(isRegistration)
{
    setWindowTitle(registration ? "Регистрация" : "Kultask");
    resize(440, 480);

    QLabel *appTitle = new QLabel("Kultask");
    QFont titleFont = appTitle->font();
    titleFont.setPixelSize(30);
    titleFont.setBold(true);
    appTitle->setFont(titleFont);
    QLabel *loginLabel = new QLabel("Логин");
    QLabel *passwordLabel = new QLabel("Пароль");
    loginLabel->setBuddy(&login);
    passwordLabel->setBuddy(&password);
    login.setPlaceholderText("Введите логин");
    password.setPlaceholderText("Введите пароль");
    password.setEchoMode(QLineEdit::Password);

    QPushButton *submit = new QPushButton(registration ? "Зарегистрироваться" : "Войти");
    QPushButton *second = new QPushButton(registration ? "Отмена" : "Регистрация");
    submit->setProperty("buttonRole", "primary");
    submit->setMinimumHeight(42);
    second->setMinimumHeight(40);
    submit->setDefault(true);

    QFrame *panel = new QFrame;
    panel->setObjectName("loginPanel");
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(36, 24, 36, 24);
    layout->addStretch();
    layout->addWidget(panel);
    layout->addStretch();

    QVBoxLayout *form = new QVBoxLayout(panel);
    form->setContentsMargins(28, 24, 28, 24);
    form->setSpacing(8);
    form->addWidget(appTitle, 0, Qt::AlignHCenter);
    form->addSpacing(12);
    form->addWidget(loginLabel);
    form->addWidget(&login);
    form->addSpacing(4);
    form->addWidget(passwordLabel);
    form->addWidget(&password);
    form->addSpacing(8);
    form->addWidget(submit);
    form->addWidget(second);

    connect(submit, &QPushButton::clicked, this, &LoginForm::submitForm);
    if (registration)
    {
        connect(second, &QPushButton::clicked, this, &QDialog::reject);
    }
    else
    {
        connect(second, &QPushButton::clicked, this, &LoginForm::openRegistration);
    }
}

void LoginForm::submitForm()
{
    try
    {
        loginName = login.text().trimmed();
        const string loginText = loginName.toStdString();
        const string passwordText = password.text().toStdString();
        if (registration)
        {
            registerUser(db, loginText, passwordText);
            QMessageBox::information(this, "Регистрация", "Учётная запись создана");
        }
        else
        {
            userId = loginUser(db, loginText, passwordText);
        }
        if (!registration && userId == 0)
        {
            QMessageBox::warning(this, "Вход", "Неверный логин или пароль");
            password.clear();
            password.setFocus();
            return;
        }
        password.clear();
        accept();
    }
    catch (const exception &error)
    {
        QMessageBox::warning(this, "Ошибка", QString::fromUtf8(error.what()));
    }
}

void LoginForm::openRegistration()
{
    LoginForm form(this, true, db);
    if (form.exec() == QDialog::Accepted)
    {
        login.setText(form.loginName);
        password.clear();
        password.setFocus();
    }
}

static bool runWindow(QDialog &window)
{
    QEventLoop loop;
    QObject::connect(&window, &QDialog::finished, &loop, &QEventLoop::quit);
    window.show();
    loop.exec();
    return window.result() == QDialog::Accepted;
}

void showLogin(PGconn *db)
{
    while (true)
    {
        LoginForm login(nullptr, false, db);
        if (!runWindow(login) || login.userId <= 0)
        {
            return;
        }

        TasksWindow tasks(db, login.loginName, login.userId);
        if (!runWindow(tasks))
        {
            return;
        }
    }
}
