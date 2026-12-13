#include "gui.h"
#include "hash.h"
#include <QApplication>
#include <QDir>
#include <QLocale>
#include <QLockFile>
#include <QMessageBox>
#include <QStandardPaths>
#include <stdexcept>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("Kultask");
    app.setQuitOnLastWindowClosed(false);
    QLocale::setDefault(QLocale(QLocale::Russian, QLocale::Russia));
    applyTheme(app);

    try
    {
        initHash();
        QString baseDir = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
        QDir dataDir(QDir(baseDir).filePath("kultask"));
        if (baseDir.isEmpty() || !dataDir.mkpath("."))
        {
            throw std::runtime_error("Не удалось открыть папку данных Kultask");
        }

        // Два экземпляра программы могут одновременно перезаписать одни и те же файлы.
        QLockFile lock(dataDir.filePath("kultask.lock"));
        lock.setStaleLockTime(0);
        if (!lock.tryLock(0))
        {
            throw std::runtime_error("Kultask уже открыт или папка данных недоступна");
        }
        showLogin(dataDir.path());
    }
    catch (const std::exception &error)
    {
        QMessageBox::warning(nullptr, "Kultask", QString::fromUtf8(error.what()));
        return 1;
    }
    return 0;
}
