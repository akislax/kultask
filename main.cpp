#include "task.h"
#include <iostream>
using namespace std;

enum class OptionForMenu
{
    Exit = 0,
    AddTask = 1,
    PrintAllTask = 2,
    EditTask = 3,
    DeleteTask = 4,
    FindTask = 5,
    SortTask = 6,
    FilterTask = 7,
    CreateSecondFile = 8,
    PrintSecondFile = 9,
    Statistics = 10
};

int main()
{


    const char* FILE_NAME = "tasks.dat";
    OptionForMenu choice;

    cout << "Добро пожаловать в Kultask!\n";

    do
    {
        cout << "\n========== Kultask ==========\n";
        cout << "1 - Добавить задачу\n";
        cout << "2 - Показать задачи\n";
        cout << "3 - Изменить задачу\n";
        cout << "4 - Удалить задачу\n";
        cout << "5 - Найти задачу\n";
        cout << "6 - Сортировать задачи\n";
        cout << "7 - Фильтровать задачи\n";
        cout << "8 - Сформировать второй файл\n";
        cout << "9 - Показать второй файл\n";
        cout << "10 - Статистика задач\n";
        cout << "0 - Выход\n";

        cout << "\nВыберите действие: ";

        int input;
        cin >> input;

        if (cin.fail())
        {
            cout << "Нужно ввести число\n";
            cin.clear();
            cin.ignore(10000, '\n');
            choice = static_cast<OptionForMenu>(-1);
            continue;
        }

        cin.ignore(10000, '\n');
        choice = static_cast<OptionForMenu>(input);

        switch (choice)
        {
        case OptionForMenu::AddTask:
            addTask(FILE_NAME);
            break;

        case OptionForMenu::PrintAllTask:
            printAllTasks(FILE_NAME);
            break;

        case OptionForMenu::EditTask:
        case OptionForMenu::DeleteTask:
        case OptionForMenu::FindTask:
        case OptionForMenu::SortTask:
        case OptionForMenu::FilterTask:
        case OptionForMenu::CreateSecondFile:
        case OptionForMenu::PrintSecondFile:
        case OptionForMenu::Statistics:
            cout << "Функция пока не реализована\n";
            break;

        case OptionForMenu::Exit:
            cout << "Завершение работы Kultask\n";
            break;

        default:
            cout << "Нет такого пункта меню\n";
        }

    } while (choice != OptionForMenu::Exit);

    return 0;
}