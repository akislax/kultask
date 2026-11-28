#include "task.h"
#include <fstream>
#include <iostream>
#include <string>
#include <cstring>
using namespace std;

int getDaysInMonth(int month, int year)
{
    if (month < 1 || month > 12)
    {
        return 0;
    }
    if (month == 2)
    {
        if (year % 400 == 0 || (year % 4 == 0 && year % 100 != 0))
        {
            return 29;
        }
        else
        {
            return 28;
        }
    }
    if (month == 4 || month == 6 || month == 9 || month == 11)
    {
        return 30;
    }
    else
    {
        return 31;
    }
}
int getNextId(const char *filename)
{
    ifstream file(filename, ios::binary);
    int maxId = 0;

    Task t;
    // здесь конста нету так как мы копируем из файла и кладем их в t то есть t меняется
    while (file.read(reinterpret_cast<char *>(&t), sizeof(Task)))
    {
        if (t.id > maxId)
        {
            maxId = t.id;
        }
    }
    return maxId + 1;
}
// функция нужна для получения нормального ввода от пользователя
// название подсказки, типо Название,  адрес массива куда кладем, и размер массива
void readText(const char *prompt, char *buffer, int bufferSize)
{
    string input;
    while (true)
    {
        cout << prompt;
        getline(cin, input);

        if (input.empty())
        {
            cout << "Поле не может быть пустым\n";
            continue; // возвращение в начало цикла
        }

        if ((int)input.size() >= bufferSize)
        {
            cout << "Слишком длинный текст\n";
            continue;
        }
        break;
    }
    strcpy(buffer, input.c_str()); // копирование из инпута в наш массива из структуры
}

void printAllTasks(const char *filename)
{
    ifstream file(filename, ios::binary);

    if (!file)
    {
        cout << "Не удалось открыть файл задач\n";
        return;
    }

    Task t;
    bool found = false;

    cout << "\n========== Мои задачи ==========\n";

    while (file.read(reinterpret_cast<char *>(&t), sizeof(Task)))
    {
        found = true;

        cout << t.id << ". " << t.title
             << " | " << t.category
             << " | приоритет " << t.priority
             << " | до " << t.day << "." << t.month << "." << t.year;

        if (t.done)
        {
            cout << " | Выполнена\n";
        }
        else
        {
            cout << " | Не выполнена\n";
        }
    }

    if (file.bad() || !file.eof() || file.gcount() != 0)
    {
        cout << "Ошибка чтения файла задач\n";
        return;
    }

    if (!found)
    {
        cout << "Список задач пуст\n";
    }
}

void printAllTasks(const char *filename)
{
    ifstream file(filename, ios::binary);
    if (!file)
    {
        cout << "Задач пока нет\n";
        return;
    }

    Task t;
    while (file.read(reinterpret_cast<char *>(&t), sizeof(Task)))
    {
        cout << t.id << ". " << t.title << " | " << t.category << " | приоритет " << t.priority << " | до " << t.day << "." << t.month << "." << t.year << "\n";
    }
    // а здесь конста нету так как мы перекладываем значения из файла в пустю коробку, которую создали в 32 строчке
}