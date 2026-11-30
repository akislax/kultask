#include "task.h"
#include <iostream>
#include <string>
#include <sstream>
#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

const char* FILE_NAME = "tasks.dat";

enum class OptionForMenu
{
    Exit = 0,
    AddTask = 1,
    PrintAllTask = 2,
    DeleteTask = 3,
    EditTask = 4,
    ChangeTaskStatus = 5,
    SearchTask = 6
};

int main()
{
    const int ownerId = 0;
    while (true)
    {
        cout << "\nKultask\n";
        cout << "1. Добавить задачу\n";
        cout << "2. Просмотреть задачи\n";
        cout << "3. Удалить задачу\n";
        cout << "4. Редактировать задачу\n";
        cout << "5. Изменить статус задачи\n";
        cout << "6. Найти задачу\n";
        cout << "0. Выход\n";
        cout << "Выберите действие: ";
        string line;
        if (!getline(cin, line))
            return 0;
        stringstream ss(line);
        int number;
        char extra;
        if (!(ss >> number) || ss >> extra)
        {
            cout << "Некорректная команда\n";
            continue;
        }
        OptionForMenu option = static_cast<OptionForMenu>(number);
        switch (option)
        {
            case OptionForMenu::AddTask:
                addTask(FILE_NAME, ownerId);
                break;
            case OptionForMenu::PrintAllTask:
                printAllTasks(FILE_NAME, ownerId);
                break;
            case OptionForMenu::DeleteTask:
                deleteTask(FILE_NAME, ownerId);
                break;
            case OptionForMenu::EditTask:
                editTask(FILE_NAME, ownerId);
                break;
            case OptionForMenu::ChangeTaskStatus:
                changeTaskStatus(FILE_NAME, ownerId);
                break;
            case OptionForMenu::SearchTask:
                searchTask(FILE_NAME, ownerId);
                break;
            case OptionForMenu::Exit:
                return 0;
            default:
                cout << "Некорректная команда\n";
        }
    }
}
