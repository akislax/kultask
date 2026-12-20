#include "users.h"
#include "login_window.h"
#include "theme.h"
#include <QApplication>
#include <QIcon>
#include <QLocale>
#include <QMessageBox>
#include <exception>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("Kultask");
    app.setWindowIcon(QIcon(":/resources/icon.png"));
    app.setQuitOnLastWindowClosed(false);
    QLocale::setDefault(QLocale(QLocale::Russian, QLocale::Russia));
    applyTheme(app);

    try
    {
        ServerConnection server;
        showLogin(&server);
    }
    catch (const std::exception &error)
    {
        QMessageBox::warning(nullptr, "Kultask", QString::fromUtf8(error.what()));
        return 1;
    }
    return 0;
}
