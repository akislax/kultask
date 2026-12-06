#include "reports.h"
#include "task.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace std;

const string COMPLETED_FILE = "completed.dat";

void saveCompletedTasks(const string &file_name, int owner_id)
{
    ifstream input(file_name, ios::binary);
    if (!input)
    {
        throw runtime_error("Не удалось открыть файл задач");
    }

    string temp_name = COMPLETED_FILE + ".tmp";
    ofstream output(temp_name, ios::binary);
    if (!output)
    {
        throw runtime_error("Не удалось создать временный файл");
    }

    bool found = false;
    Task task;
    while (readTask(input, task))
    {
        if (task.owner_id == owner_id && task.done == 1)
        {
            writeTask(output, task);
            found = true;
        }
    }

    if (input.bad() || !input.eof())
    {
        throw runtime_error("Не удалось прочитать файл задач");
    }

    output.close();
    if (!output)
    {
        throw runtime_error("Не удалось сохранить выполненные задачи");
    }

    filesystem::rename(temp_name, COMPLETED_FILE);
    if (found)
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
