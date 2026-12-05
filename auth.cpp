#include "auth.h"
#include <iostream>
#include <fstream>
#include <stdexcept>
#include <filesystem>
#include <cstdio>
#include <climits>
#include <QPasswordDigestor>
#include <QCryptographicHash>
#include <QByteArray>
#include <QUuid>
#include <conio.h>

using namespace std;

// Запись строки в бинарный файл
void writeString(ofstream &file, const string &text)
{
    if (text.length() > 255)
    {
        throw runtime_error("Слишком длинная строка");
    }

    file.put(text.length());
    file.write(text.data(), text.length());

    if (!file)
    {
        throw runtime_error("Ошибка записи");
    }
}

// Чтение строки из бинарного файла
string readString(ifstream &file)
{
    int length = file.get();

    if (!file)
    {
        throw runtime_error("Ошибка чтения длины строки");
    }

    string text(length, ' ');
    file.read(text.data(), length);

    if (!file)
    {
        throw runtime_error("Ошибка чтения строки");
    }

    return text;
}

// Запись одного пользователя
void writeUser(ofstream &file, const User &user)
{
    writeString(file, to_string(user.id));
    writeString(file, user.login);
    writeString(file, user.password_hash);
    writeString(file, user.salt);
}

// Чтение одного пользователя
User readUser(ifstream &file)
{
    User user;
    string id_text = readString(file);

    try
    {
        user.id = stoi(id_text);
    }
    catch (const logic_error &)
    {
        throw runtime_error("Некорректный ID пользователя");
    }

    user.login = readString(file);
    user.password_hash = readString(file);
    user.salt = readString(file);

    if (user.id <= 0 || to_string(user.id) != id_text || user.login.empty() || user.password_hash.length() != 64 || user.salt.length() != 38)
    {
        throw runtime_error("Некорректные данные в файле пользователей");
    }

    return user;
}

// Проверка уникальности логина
bool loginExists(const string &login)
{
    if (!filesystem::exists("users.dat"))
    {
        return false;
    }

    ifstream file("users.dat", ios::binary);

    if (!file)
    {
        throw runtime_error("Не удалось открыть файл пользователей");
    }

    while (file.peek() != EOF)
    {
        User user = readUser(file);

        if (user.login == login)
        {
            return true;
        }
    }

    if (file.fail())
    {
        throw runtime_error("Ошибка чтения файла");
    }

    return false;
}

// Хеширование пароля с солью
string hashPassword(const string &password, const string &salt)
{
    auto hash = QPasswordDigestor::deriveKeyPbkdf2(QCryptographicHash::Sha256, QByteArray::fromStdString(password), QByteArray::fromStdString(salt), 600000, 32);

    if (hash.isEmpty())
    {
        throw runtime_error("Ошибка хеширования");
    }

    return hash.toHex().toStdString();
}

// Создание случайной соли
string generateSalt()
{
    return QUuid::createUuid().toString().toStdString();
}

// Регистрация пользователя
void registerUser(const string &login, const string &password)
{
    if (login.empty() || password.empty() || login.length() > 255 || login.find_first_not_of(" \t") == string::npos)
    {
        throw runtime_error("Некорректные данные");
    }

    if (loginExists(login))
    {
        throw runtime_error("Логин уже занят");
    }

    ofstream output("users.tmp", ios::binary);

    if (!output)
    {
        throw runtime_error("Не удалось создать временный файл");
    }

    int max_id = 0;

    if (filesystem::exists("users.dat"))
    {
        ifstream file("users.dat", ios::binary);

        if (!file)
        {
            throw runtime_error("Не удалось открыть файл пользователей");
        }

        while (file.peek() != EOF)
        {
            User user = readUser(file);

            if (user.id > max_id)
            {
                max_id = user.id;
            }

            writeUser(output, user);
        }

        if (file.fail())
        {
            throw runtime_error("Ошибка чтения файла");
        }
    }

    if (max_id == INT_MAX)
    {
        throw runtime_error("Невозможно создать новый ID");
    }

    User new_user;
    new_user.id = max_id + 1;
    new_user.login = login;
    new_user.salt = generateSalt();
    new_user.password_hash = hashPassword(password, new_user.salt);

    writeUser(output, new_user);

    output.close();

    if (!output)
    {
        throw runtime_error("Ошибка сохранения пользователя");
    }

    // Заменяем основной файл только после успешной записи
    filesystem::rename("users.tmp", "users.dat");
    cout << "Учётная запись создана\n";
}

// Вход в учётную запись
int loginUser(const string &login, const string &password)
{
    if (!filesystem::exists("users.dat"))
    {
        return 0;
    }

    ifstream file("users.dat", ios::binary);

    if (!file)
    {
        throw runtime_error("Не удалось открыть файл пользователей");
    }

    while (file.peek() != EOF)
    {
        User user = readUser(file);

        if (user.login == login)
        {
            if (hashPassword(password, user.salt) == user.password_hash)
            {
                return user.id;
            }

            return 0;
        }
    }

    if (file.fail())
    {
        throw runtime_error("Ошибка чтения файла");
    }

    return 0;
}

// Скрытый ввод пароля в Windows
string readPassword()
{
    string password;

    while (true)
    {
        int symbol = _getch();

        if (symbol == 13)
        {
            break;
        }
        else if (symbol == 27)
        {
            cout << '\n';
            throw runtime_error("Операция отменена");
        }
        else if (symbol == 8)
        {
            if (!password.empty())
            {
                password.pop_back();
                cout << "\b \b" << flush;
            }
        }
        else if (symbol == 0 || symbol == 224)
        {
            _getch();
        }
        else if (symbol >= 32 && symbol <= 126)
        {
            password += char(symbol);
            cout << "*" << flush;
        }
    }

    cout << '\n';
    return password;
}
