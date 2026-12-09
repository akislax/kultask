#include "task.h"
#include "auth.h"
#include "reports.h"
#include <QApplication>
#include <iostream>
#include <string>
#include <stdexcept>
#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

const char* FILE_NAME = "tasks.dat";

enum class OptionForMenu
{
    Logout = 0,
    AddTask = 1,
    PrintAllTask = 2,
    DeleteTask = 3,
    EditTask = 4,
    ChangeTaskStatus = 5,
    SearchTask = 6,
    SaveCompletedTasks = 7,
    PrintCompletedTasks = 8,
    Statistics = 9,
    SortTasks = 10,
    FilterTasks = 11
};

void showLogin();

int runConsole()
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    int owner_id = 0;

    while (true)
    {
        try
        {
            if (owner_id == 0)
            {
                cout << "\nKultask\n";
                cout << "1. Вход\n";
                cout << "2. Регистрация\n";
                cout << "0. Выход\n";

                int number = readNumber("Выберите действие: ");

                if (number == 0)
                {
                    return 0;
                }

                if (number != 1 && number != 2)
                {
                    cout << "Некорректная команда\n";
                    continue;
                }

                string login;
                cout << "Введите логин: ";
                if (!getline(cin, login))
                {
                    return 0;
                }

                cout << "Введите пароль: " << flush;
                string password = readPassword();

                if (number == 1)
                {
                    owner_id = loginUser(login, password);

                    if (owner_id == 0)
                    {
                        cout << "Неверный логин или пароль\n";
                    }
                    else
                    {
                        cout << "Вход выполнен\n";
                    }
                }
                else
                {
                    registerUser(login, password);
                }
            }
            else
            {
                cout << "\nKultask\n";
                cout << "1. Добавить задачу\n";
                cout << "2. Просмотреть задачи\n";
                cout << "3. Удалить задачу\n";
                cout << "4. Редактировать задачу\n";
                cout << "5. Изменить статус задачи\n";
                cout << "6. Найти задачу\n";
                cout << "7. Сохранить выполненные задачи\n";
                cout << "8. Просмотреть выполненные задачи\n";
                cout << "9. Статистика\n";
                cout << "10. Сортировка задач\n";
                cout << "11. Фильтр задач\n";
                cout << "0. Выход из аккаунта\n";

                int number = readNumber("Выберите действие: ");
                OptionForMenu option = static_cast<OptionForMenu>(number);

                switch (option)
                {
                    case OptionForMenu::AddTask:
                        addTask(FILE_NAME, owner_id);
                        break;
                    case OptionForMenu::PrintAllTask:
                        printAllTasks(FILE_NAME, owner_id);
                        break;
                    case OptionForMenu::DeleteTask:
                        deleteTask(FILE_NAME, owner_id);
                        break;
                    case OptionForMenu::EditTask:
                        editTask(FILE_NAME, owner_id);
                        break;
                    case OptionForMenu::ChangeTaskStatus:
                        changeTaskStatus(FILE_NAME, owner_id);
                        break;
                    case OptionForMenu::SearchTask:
                        searchTask(FILE_NAME, owner_id);
                        break;
                    case OptionForMenu::SaveCompletedTasks:
                        saveCompletedTasks(FILE_NAME, owner_id);
                        break;
                    case OptionForMenu::PrintCompletedTasks:
                        printCompletedTasks(owner_id);
                        break;
                    case OptionForMenu::Statistics:
                        printStatistics(FILE_NAME, owner_id);
                        break;
                    case OptionForMenu::SortTasks:
                        printSortedTasks(FILE_NAME, owner_id);
                        break;
                    case OptionForMenu::FilterTasks:
                        printFilteredTasks(FILE_NAME, owner_id);
                        break;
                    case OptionForMenu::Logout:
                        owner_id = 0;
                        cout << "Выход из аккаунта\n";
                        break;
                    default:
                        cout << "Некорректная команда\n";
                }
            }
        }
        catch (const exception &error)
        {
            if (!cin)
            {
                return 0;
            }
            cout << error.what() << '\n';
        }
    }
}

int main(int argc, char *argv[])
{
    if (argc > 1 && string(argv[1]) == "--console")
    {
        return runConsole();
    }

    QApplication app(argc, argv);
    showLogin();
    return 0;
}
