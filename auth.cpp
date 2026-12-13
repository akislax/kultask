#include "auth.h"
#include "hash.h"
#include "task.h"
#include <QDataStream>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <climits>
#include <stdexcept>

using namespace std;

const unsigned int userFormat = 0x4B555301; // Отметка формата уже записанных пользователей.
const unsigned int maxLoginLength = 255;

static bool openUsers(QFile &file, bool missingOk = false)
{
    if (file.open(QIODevice::ReadOnly))
    {
        return true;
    }
    QFileInfo info(file.fileName());
    if (missingOk && !info.exists() && !info.isSymLink())
    {
        return false;
    }
    throw runtime_error("Не удалось открыть список пользователей");
}

static void checkLogin(const string &login)
{
    if (login.size() > maxLoginLength)
    {
        throw runtime_error("Слишком длинный логин");
    }
    if (!validText(login, maxLoginLength))
    {
        throw runtime_error("Введите логин");
    }
}

static bool readUser(QDataStream &input, User &user)
{
    if (input.atEnd())
    {
        return false;
    }
    unsigned int format = 0;
    input >> format >> user.id;
    if (input.status() != QDataStream::Ok || format != userFormat || user.id <= 0)
    {
        throw runtime_error("Не удалось прочитать список пользователей. Проверьте файл");
    }

    user.login = readText(input, maxLoginLength);
    user.passwordHash = readText(input, 127);
    if (!validText(user.login, maxLoginLength) || user.passwordHash.find("$argon2id$") != 0)
    {
        throw runtime_error("Некорректная запись в списке пользователей");
    }
    return true;
}

static void writeUser(QDataStream &output, const User &user)
{
    output << userFormat << user.id;
    writeText(output, user.login);
    writeText(output, user.passwordHash);
    if (output.status() != QDataStream::Ok)
    {
        throw runtime_error("Не удалось записать учётную запись");
    }
}

void registerUser(const QString &fileName, const string &login, const string &password)
{
    checkLogin(login);
    if (password.empty())
    {
        throw runtime_error("Введите пароль");
    }

    QFile file(fileName);
    bool hasUsers = openUsers(file, true);
    QSaveFile tempFile(fileName);
    if (!tempFile.open(QIODevice::WriteOnly))
    {
        throw runtime_error("Не удалось сохранить учётную запись");
    }

    QDataStream input(&file), output(&tempFile);
    // В старых файлах использована версия Qt 6.0. Для записи нужна та же версия.
    input.setVersion(QDataStream::Qt_6_0);
    output.setVersion(QDataStream::Qt_6_0);
    int maxId = 0;
    User user;
    while (hasUsers && readUser(input, user))
    {
        if (user.login == login)
        {
            throw runtime_error("Логин уже занят");
        }
        if (user.id > maxId)
        {
            maxId = user.id;
        }
        writeUser(output, user);
    }
    if (maxId == INT_MAX)
    {
        throw runtime_error("Нельзя создать новую учётную запись");
    }

    User newUser;
    newUser.id = maxId + 1;
    newUser.login = login;
    newUser.passwordHash = hashPassword(password);
    writeUser(output, newUser);

    file.close();
    if (!tempFile.commit())
    {
        throw runtime_error("Не удалось сохранить учётную запись");
    }
}

int loginUser(const QString &fileName, const string &login, const string &password)
{
    if (!validText(login, maxLoginLength) || password.empty())
    {
        return 0;
    }

    QFile file(fileName);
    if (!openUsers(file, true))
    {
        return 0;
    }
    QDataStream input(&file);
    input.setVersion(QDataStream::Qt_6_0);

    User user;
    while (readUser(input, user))
    {
        if (user.login != login)
        {
            continue;
        }
        if (!verifyPassword(password, user.passwordHash))
        {
            break;
        }
        return user.id;
    }
    return 0;
}

static User findUser(const QString &fileName, int userId)
{
    QFile file(fileName);
    openUsers(file);

    QDataStream input(&file);
    input.setVersion(QDataStream::Qt_6_0);
    User user;
    while (readUser(input, user))
    {
        if (user.id == userId)
        {
            return user;
        }
    }
    throw runtime_error("Учётная запись не найдена");
}

static void saveUser(const QString &fileName, const User &changedUser)
{
    QFile file(fileName);
    openUsers(file);
    QSaveFile tempFile(fileName);
    if (!tempFile.open(QIODevice::WriteOnly))
    {
        throw runtime_error("Не удалось сохранить учётную запись");
    }

    QDataStream input(&file), output(&tempFile);
    input.setVersion(QDataStream::Qt_6_0);
    output.setVersion(QDataStream::Qt_6_0);

    bool found = false;
    User user;
    while (readUser(input, user))
    {
        if (user.id == changedUser.id)
        {
            if (found)
            {
                throw runtime_error("В файле повторяется учётная запись");
            }
            user = changedUser;
            found = true;
        }
        else if (user.login == changedUser.login)
        {
            throw runtime_error("Логин уже занят");
        }
        writeUser(output, user);
    }
    if (!found)
    {
        throw runtime_error("Учётная запись не найдена");
    }

    file.close();
    if (!tempFile.commit())
    {
        throw runtime_error("Не удалось сохранить учётную запись");
    }
}

void changeLogin(const QString &fileName, int userId, const string &newLogin)
{
    checkLogin(newLogin);
    User user = findUser(fileName, userId);
    user.login = newLogin;
    saveUser(fileName, user);
}

void changePassword(const QString &fileName, int userId, const string &password, const string &newPassword)
{
    if (password.empty() || newPassword.empty())
    {
        throw runtime_error("Введите текущий и новый пароли");
    }
    User user = findUser(fileName, userId);
    if (!verifyPassword(password, user.passwordHash))
    {
        throw runtime_error("Неверный текущий пароль");
    }
    user.passwordHash = hashPassword(newPassword);
    saveUser(fileName, user);
}

static bool prepareTaskRemoval(QSaveFile &outputFile, int userId)
{
    QFile file(outputFile.fileName());
    if (!openTaskFile(file, true))
    {
        return false;
    }
    if (!outputFile.open(QIODevice::WriteOnly))
    {
        throw runtime_error("Не удалось подготовить файл задач к удалению записей");
    }

    QDataStream input(&file), output(&outputFile);
    input.setVersion(QDataStream::Qt_6_0);
    output.setVersion(QDataStream::Qt_6_0);
    Task task;
    while (readTask(input, task))
    {
        if (task.ownerId != userId)
        {
            writeTask(output, task);
        }
    }
    if (file.error() != QFileDevice::NoError)
    {
        throw runtime_error("Не удалось прочитать файл задач");
    }
    return true;
}

void deleteUser(const QString &usersFile, const QString &tasksFile, const QString &completedFile, int userId, const string &password)
{
    if (password.empty())
    {
        throw runtime_error("Введите текущий пароль");
    }

    QFile file(usersFile);
    openUsers(file);
    QSaveFile tempUsers(usersFile);
    if (!tempUsers.open(QIODevice::WriteOnly))
    {
        throw runtime_error("Не удалось подготовить список пользователей к удалению записи");
    }

    QDataStream input(&file), output(&tempUsers);
    input.setVersion(QDataStream::Qt_6_0);
    output.setVersion(QDataStream::Qt_6_0);
    bool found = false;
    User user;
    while (readUser(input, user))
    {
        if (user.id != userId)
        {
            writeUser(output, user);
            continue;
        }
        if (found)
        {
            throw runtime_error("В файле повторяется учётная запись");
        }
        if (!verifyPassword(password, user.passwordHash))
        {
            throw runtime_error("Неверный текущий пароль");
        }
        found = true;
    }
    if (file.error() != QFileDevice::NoError)
    {
        throw runtime_error("Не удалось прочитать список пользователей");
    }
    if (!found)
    {
        throw runtime_error("Учётная запись не найдена");
    }
    file.close();

    QSaveFile tempTasks(tasksFile), tempCompleted(completedFile);
    bool hasTasks = prepareTaskRemoval(tempTasks, userId);
    bool hasCompleted = prepareTaskRemoval(tempCompleted, userId);

    // Учётная запись остаётся в файле, пока сохраняются изменения в обоих файлах задач.
    if (hasTasks && !tempTasks.commit())
    {
        throw runtime_error("Не удалось сохранить tasks.dat");
    }
    if (hasCompleted && !tempCompleted.commit())
    {
        throw runtime_error("Не удалось сохранить completed.dat. Часть задач могла быть удалена");
    }
    if (!tempUsers.commit())
    {
        throw runtime_error("Не удалось сохранить users.dat. Связанные задачи уже удалены");
    }
}
