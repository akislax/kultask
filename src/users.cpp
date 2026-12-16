#include "users.h"
#include "password.h"
#include "tasks.h"
#include <QByteArray>
#include <QDataStream>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <climits>
#include <cstdio>
#include <stdexcept>

using namespace std;

const unsigned int userFormat = 0x4B555301; // отметка формата уже записанных пользователей
const unsigned int maxLoginLength = 255;

// открываем список пользователей, при регистрации допускаем отсутствие файла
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

// проверяем допустимость логина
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

// читаем и проверяем одну запись пользователя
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

// записываем одну учётную запись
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

// проверяем уникальность логина и назначаем id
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

    QDataStream input(&file);
    QDataStream output(&tempFile);
    // в старых файлах использована версия Qt 6.0. Для записи нужна та же версия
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

    if (file.isOpen() && file.error() != QFileDevice::NoError)
    {
        throw runtime_error("Не удалось прочитать список пользователей");
    }
    file.close();
    if (!tempFile.commit())
    {
        throw runtime_error("Не удалось сохранить учётную запись");
    }
}

// ищем логин и проверяем пароль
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
    if (file.error() != QFileDevice::NoError)
    {
        throw runtime_error("Не удалось прочитать список пользователей");
    }
    return 0;
}

// ищем пользователя по id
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
    if (file.error() != QFileDevice::NoError)
    {
        throw runtime_error("Не удалось прочитать список пользователей");
    }
    throw runtime_error("Учётная запись не найдена");
}

// заменяем запись пользователя через временный файл
static void saveUser(const QString &fileName, const User &changedUser)
{
    QFile file(fileName);
    openUsers(file);
    QSaveFile tempFile(fileName);
    if (!tempFile.open(QIODevice::WriteOnly))
    {
        throw runtime_error("Не удалось сохранить учётную запись");
    }

    QDataStream input(&file);
    QDataStream output(&tempFile);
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

    if (file.isOpen() && file.error() != QFileDevice::NoError)
    {
        throw runtime_error("Не удалось прочитать список пользователей");
    }
    file.close();
    if (!tempFile.commit())
    {
        throw runtime_error("Не удалось сохранить учётную запись");
    }
}

// меняем логин без изменения id
void changeLogin(const QString &fileName, int userId, const string &newLogin)
{
    checkLogin(newLogin);
    User user = findUser(fileName, userId);
    user.login = newLogin;
    saveUser(fileName, user);
}

// проверяем старый пароль перед сменой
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

// наличие первого каталога означает, что удаление нужно откатить
static const QString deletionBackup = ".kultask-delete-backup";
static const QString deletionStaging = ".kultask-delete-staging";
static const QStringList deletionFiles = {"tasks.dat", "completed.dat", "users.dat"};

// переименовываем файл или каталог без копирования
static bool renameDeletionPath(const QString &source, const QString &target)
{
    const QByteArray sourceName = QFile::encodeName(source);
    const QByteArray targetName = QFile::encodeName(target);
    return std::rename(sourceName.constData(), targetName.constData()) == 0;
}

// удаляем только обычный служебный каталог
static bool removeDeletionStaging(const QDir &dataDir)
{
    QFileInfo info(dataDir.filePath(deletionStaging));
    if (info.isSymLink())
    {
        return false;
    }
    if (!info.exists())
    {
        return true;
    }
    if (!info.isDir())
    {
        return false;
    }
    return QDir(info.filePath()).removeRecursively();
}

// проверяем наличие незавершённого удаления
bool hasPendingUserDeletion(const QString &dataPath)
{
    QFileInfo info(QDir(dataPath).filePath(deletionBackup));
    return info.exists() || info.isSymLink();
}

// возвращаем исходные файлы перед запуском или после ошибки
void recoverUserDeletion(const QString &dataPath)
{
    QDir dataDir(dataPath);
    if (hasPendingUserDeletion(dataPath))
    {
        QFileInfo info(dataDir.filePath(deletionBackup));
        if (!info.isDir() || info.isSymLink())
        {
            throw runtime_error("Не удалось открыть резервные копии удаления учётной записи");
        }

        QDir backup(info.filePath());
        for (const QString &name : deletionFiles)
        {
            QFileInfo saved(backup.filePath(name));
            if (!saved.exists() && !saved.isSymLink())
            {
                continue;
            }

            // переименование заменяет файл без повторной записи его содержимого
            if (saved.isSymLink() || !saved.isFile() ||
                !renameDeletionPath(saved.filePath(), dataDir.filePath(name)))
            {
                throw runtime_error("Не удалось восстановить данные. Резервные копии оставлены для следующего запуска");
            }
        }
        if (!dataDir.rmdir(deletionBackup))
        {
            throw runtime_error("Не удалось завершить восстановление данных");
        }
    }

    // в этом каталоге могут остаться копии до начала или после завершения удаления
    removeDeletionStaging(dataDir);
}

// сохраняем исходные файлы до первой замены
static void backupUserFiles(const QDir &dataDir)
{
    if (!removeDeletionStaging(dataDir) ||
        !dataDir.mkdir(deletionStaging, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner))
    {
        throw runtime_error("Не удалось подготовить каталог резервных копий");
    }

    QDir staging(dataDir.filePath(deletionStaging));
    // отсутствующие файлы удаление не создаёт, копировать их не нужно
    for (const QString &name : deletionFiles)
    {
        QString path = dataDir.filePath(name);
        if (QFileInfo::exists(path) && !QFile::copy(path, staging.filePath(name)))
        {
            removeDeletionStaging(dataDir);
            throw runtime_error("Не удалось создать резервные копии");
        }
    }
    if (!renameDeletionPath(staging.path(), dataDir.filePath(deletionBackup)))
    {
        removeDeletionStaging(dataDir);
        throw runtime_error("Не удалось создать резервные копии");
    }
}

// переносим во временный файл записи других владельцев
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

    QDataStream input(&file);
    QDataStream output(&outputFile);
    input.setVersion(QDataStream::Qt_6_0);
    output.setVersion(QDataStream::Qt_6_0);
    Task task;
    while (readTask(input, task))
    {
        if (task.userId != userId)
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

// удаляем связанные записи, затем аккаунт, с возможностью восстановления
void deleteUser(const QString &usersFile, const QString &tasksFile, const QString &completedFile, int userId, const string &password)
{
    if (password.empty())
    {
        throw runtime_error("Введите текущий пароль");
    }

    QDir dataDir(QFileInfo(usersFile).absolutePath());
    if (QFileInfo(usersFile).absoluteFilePath() != dataDir.filePath("users.dat") ||
        QFileInfo(tasksFile).absoluteFilePath() != dataDir.filePath("tasks.dat") ||
        QFileInfo(completedFile).absoluteFilePath() != dataDir.filePath("completed.dat"))
    {
        throw runtime_error("Не удалось определить файлы для удаления учётной записи");
    }
    if (hasPendingUserDeletion(dataDir.path()))
    {
        throw runtime_error("Сначала нужно восстановить данные при новом запуске Kultask");
    }

    for (const QString &name : deletionFiles)
    {
        QFileInfo info(dataDir.filePath(name));
        if (info.isSymLink() || (info.exists() && !info.isFile()))
        {
            throw runtime_error("Для удаления учётной записи нужны обычные файлы данных");
        }
    }

    if (!verifyPassword(password, findUser(usersFile, userId).passwordHash))
    {
        throw runtime_error("Неверный текущий пароль");
    }

    QFile file(usersFile);
    openUsers(file);
    QSaveFile tempUsers(usersFile);
    if (!tempUsers.open(QIODevice::WriteOnly))
    {
        throw runtime_error("Не удалось подготовить список пользователей к удалению записи");
    }

    QDataStream input(&file);
    QDataStream output(&tempUsers);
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

    QSaveFile tempTasks(tasksFile);
    QSaveFile tempCompleted(completedFile);
    bool hasTasks = prepareTaskRemoval(tempTasks, userId);
    bool hasCompleted = prepareTaskRemoval(tempCompleted, userId);

    backupUserFiles(dataDir);

    try
    {
        if (hasTasks && !tempTasks.commit())
        {
            throw runtime_error("Не удалось сохранить tasks.dat. Исходные данные восстановлены");
        }
        if (hasCompleted && !tempCompleted.commit())
        {
            throw runtime_error("Не удалось сохранить completed.dat. Исходные данные восстановлены");
        }
        if (!tempUsers.commit())
        {
            throw runtime_error("Не удалось сохранить users.dat. Исходные данные восстановлены");
        }
        // после смены имени каталога операция считается завершённой
        if (!renameDeletionPath(dataDir.filePath(deletionBackup), dataDir.filePath(deletionStaging)))
        {
            throw runtime_error("Не удалось завершить удаление. Исходные данные восстановлены");
        }
    }
    catch (...)
    {
        recoverUserDeletion(dataDir.path());
        throw;
    }

    removeDeletionStaging(dataDir);
}
