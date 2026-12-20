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

LoginForm::LoginForm(QWidget *parent, bool isRegistration, ServerConnection *connection)
    : QDialog(parent), server(connection), registration(isRegistration)
{
    if (!parent)
    {
        setWindowFlags(mainWindowFlags);
    }
    setWindowTitle("Kultask");
    if (registration)
    {
        setWindowTitle("Регистрация");
    }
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
    login.setMaxLength(255);

    QPushButton *submit = new QPushButton("Войти");
    QPushButton *second = new QPushButton("Регистрация");
    if (registration)
    {
        submit->setText("Зарегистрироваться");
        second->setText("Отмена");
    }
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
            server->registerUser(loginText, passwordText);
            QMessageBox::information(this, "Регистрация", "Учётная запись создана");
        }
        else
        {
            server->loginUser(loginText, passwordText);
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
    LoginForm form(this, true, server);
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

void showLogin(ServerConnection *server)
{
    while (true)
    {
        LoginForm login(nullptr, false, server);
        if (!runWindow(login) || !server->hasSession())
        {
            return;
        }

        TasksWindow tasks(server, login.loginName);
        bool returnToLogin = runWindow(tasks);
        try
        {
            server->logout();
        }
        catch (const exception &error)
        {
            if (server->hasSession())
            {
                QMessageBox::warning(nullptr, "Выход", "Не удалось завершить сессию на сервере. Она истечёт автоматически.");
                return;
            }
        }
        if (!returnToLogin)
        {
            return;
        }
    }
}
