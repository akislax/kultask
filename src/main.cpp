#include "users.h"
#include "login_window.h"
#include "theme.h"
#include "password.h"
#include <QApplication>
#include <QDir>
#include <QIcon>
#include <QLocale>
#include <QLockFile>
#include <QMessageBox>
#include <stdexcept>

// запускаем приложение и блокируем папку данных
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("Kultask");
    app.setDesktopFileName("kultask");
    app.setWindowIcon(QIcon("/usr/share/icons/hicolor/256x256/apps/kultask.png"));
    app.setQuitOnLastWindowClosed(false);
    QLocale::setDefault(QLocale(QLocale::Russian, QLocale::Russia));
    applyTheme(app);

    try
    {
        initHash();

        QDir dataDir(QDir::homePath() + "/kultask");

        if (!dataDir.mkpath("."))
        {
            throw std::runtime_error("Не удалось создать папку данных");
        }

        QLockFile lock(dataDir.filePath("kultask.lock"));
        lock.setStaleLockTime(0);

        if (!lock.tryLock(0))
        {
            throw std::runtime_error("Kultask уже открыт или папка данных недоступна");
        }

        recoverUserDeletion(dataDir.path());
        showLogin(dataDir.path());
    }
    catch (const std::exception &error)
    {
        QMessageBox::warning(nullptr, "Kultask", QString::fromUtf8(error.what()));
        return 1;
    }

    return 0;
}
