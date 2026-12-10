#include "reports.h"
#include "task.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <algorithm>
#include <vector>

using namespace std;

const string COMPLETED_FILE = "completed.dat";

static ifstream openReportTasks(const string &file_name)
{
    ifstream input(file_name, ios::binary);
    if (input || filesystem::exists(file_name))
    {
        checkFile(input);
    }
    return input;
}

bool buildCompletedFile(const string &file_name, int owner_id)
{
    ifstream input = openReportTasks(file_name);

    string temp_name = COMPLETED_FILE + ".tmp";
    ofstream output(temp_name, ios::binary);
    if (!output)
    {
        throw runtime_error("Не удалось создать временный файл");
    }

    bool found = false;
    Task task;
    while (input && readTask(input, task))
    {
        if (task.owner_id == owner_id && task.done == 1)
        {
            writeTask(output, task);
            found = true;
        }
    }

    output.close();
    if (!output)
    {
        throw runtime_error("Не удалось сохранить выполненные задачи");
    }

    filesystem::rename(temp_name, COMPLETED_FILE);
    return found;
}

void saveCompletedTasks(const string &file_name, int owner_id)
{
    if (buildCompletedFile(file_name, owner_id))
    {
        cout << "Второй файл сформирован\n";
    }
    else
    {
        cout << "Выполненных задач нет. Создан пустой файл\n";
    }
}

void printCompletedTasks(int owner_id)
{
    printAllTasks(COMPLETED_FILE, owner_id);
}

void countTasks(const string &file_name, int owner_id, int &total, int &done_count)
{
    ifstream input = openReportTasks(file_name);

    total = 0;
    done_count = 0;
    Task task;
    while (input && readTask(input, task))
    {
        if (task.owner_id == owner_id)
        {
            total++;
            if (task.done == 1)
            {
                done_count++;
            }
        }
    }

}

void printStatistics(const string &file_name, int owner_id)
{
    int total, done_count;
    countTasks(file_name, owner_id, total, done_count);
    cout << "Всего задач: " << total << '\n';
    cout << "Выполнено: " << done_count << '\n';
    cout << "Не выполнено: " << total - done_count << '\n';

    if (total == 0)
    {
        cout << "Нет данных для расчёта процента\n";
    }
    else
    {
        cout << "Процент выполнения: " << done_count * 100.0 / total << "%\n";
    }
}

void printSortedTasks(const string &file_name, int owner_id)
{
    int field = readNumber("Сортировка (1 - приоритет, 2 - дата): ");
    if (field != 1 && field != 2)
    {
        cout << "Некорректное поле сортировки\n";
        return;
    }

    int direction = readNumber("Порядок (1 - по возрастанию, 2 - по убыванию): ");
    if (direction != 1 && direction != 2)
    {
        cout << "Некорректный порядок сортировки\n";
        return;
    }

    ifstream input = openReportTasks(file_name);
    vector<Task> tasks;
    Task task;
    while (input && readTask(input, task))
    {
        if (task.owner_id == owner_id)
        {
            tasks.push_back(task);
        }
    }

    if (tasks.empty())
    {
        cout << "Список задач пуст\n";
        return;
    }

    sortTasks(tasks, field, direction);
    for (const Task &sorted_task : tasks)
    {
        sorted_task.print();
    }
}

void sortTasks(vector<Task> &tasks, int field, int direction)
{
    stable_sort(tasks.begin(), tasks.end(), [field, direction](const Task &left, const Task &right)
    {
        long long left_value = left.priority;
        long long right_value = right.priority;
        if (field == 2)
        {
            // Число в виде ГГГГММДД сравнивается по году, месяцу и дню.
            left_value = left.year * 10000LL + left.month * 100 + left.day;
            right_value = right.year * 10000LL + right.month * 100 + right.day;
        }

        if (direction == 1)
        {
            return left_value < right_value;
        }
        return left_value > right_value;
    });

}

void printFilteredTasks(const string &file_name, int owner_id)
{
    int field = readNumber("Фильтр (1 - категория, 2 - приоритет, 3 - статус): ");
    string category;
    int value = 0;

    switch (field)
    {
        case 1:
            cout << "Введите категорию: ";
            if (!getline(cin, category))
            {
                return;
            }
            if (category.find_first_not_of(" \t") == string::npos)
            {
                cout << "Категория не может быть пустой\n";
                return;
            }
            break;
        case 2:
            value = readNumber("Приоритет (1 - низкий, 2 - средний, 3 - высокий): ");
            if (value < 1 || value > 3)
            {
                cout << "Некорректный приоритет\n";
                return;
            }
            break;
        case 3:
            value = readNumber("Статус (0 - не выполнена, 1 - выполнена): ");
            if (value != 0 && value != 1)
            {
                cout << "Некорректный статус\n";
                return;
            }
            break;
        default:
            cout << "Некорректный фильтр\n";
            return;
    }

    ifstream input = openReportTasks(file_name);
    bool found = false;
    Task task;
    while (input && readTask(input, task))
    {
        if (task.owner_id == owner_id &&
            ((field == 1 && category == task.category) ||
             (field == 2 && value == task.priority) ||
             (field == 3 && value == task.done)))
        {
            task.print();
            found = true;
        }
    }

    if (!found)
    {
        cout << "Задачи не найдены\n";
    }
}
