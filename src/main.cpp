#include "users.h"
#include "login_window.h"
#include "theme.h"
#include "password.h"
#include <QApplication>
#include <QIcon>
#include <QLocale>
#include <QMessageBox>
#include <stdexcept>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("Kultask");
    app.setDesktopFileName("kultask");
    app.setWindowIcon(QIcon(":/resources/icon.png"));
    app.setQuitOnLastWindowClosed(false);
    QLocale::setDefault(QLocale(QLocale::Russian, QLocale::Russia));
    applyTheme(app);

    PGconn *db = nullptr;
    int exitCode = 0;
    try
    {
        initHash();
        db = PQconnectdb("dbname=kultask connect_timeout=5");
        if (!db || PQstatus(db) != CONNECTION_OK)
        {
            throw std::runtime_error("Не удалось подключиться к базе данных Kultask");
        }
        if (PQsetClientEncoding(db, "UTF8") != 0)
        {
            throw std::runtime_error("Не удалось настроить кодировку базы данных");
        }

        QueryResult role = runQuery(db, "SHOW is_superuser");
        if (std::string(PQgetvalue(role.get(), 0, 0)) == "on")
        {
            throw std::runtime_error("Используйте обычную роль PostgreSQL");
        }
        runQuery(db, "SELECT id, login, password_hash FROM users LIMIT 0");
        runQuery(db, "SELECT id, user_id, title, description, category, tags, priority, date, time, done, repeat FROM tasks LIMIT 0");
        showLogin(db);
    }
    catch (const std::exception &error)
    {
        QMessageBox::warning(nullptr, "Kultask", QString::fromUtf8(error.what()));
        exitCode = 1;
    }

    if (db)
    {
        PQfinish(db);
    }
    return exitCode;
}
