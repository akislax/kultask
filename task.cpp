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

void addTask(const char *filename)
{
    Task t{};
    readText("Название: ", t.title, sizeof(t.title));
    readText("Категория: ", t.category, sizeof(t.category));
    while (true)
    {
        cout << "Приоритет (1-3): ";
        cin >> t.priority;

        if (cin.fail())
        {
            cout << "Нужно ввести число\n";
            cin.clear();
            cin.ignore(10000, '\n');
            continue;
        }

        if (t.priority < 1 || t.priority > 3)
        {
            cout << "Приоритет должен быть от 1 до 3\n";
            cin.ignore(100000, '\n');
            continue;
        }

        break;
    }
    while (true)
    {
        cout << "Дедлайн (дд мм гггг): ";
        cin >> t.day >> t.month >> t.year;

        if (cin.fail())
        {
            cout << "Нужно ввести три числа\n";
            cin.clear();
            cin.ignore(10000, '\n');
            continue;
        }

        if (t.year < 1)
        {
            cout << "Год должен быть положительным\n";
            cin.ignore(10000, '\n');
            continue;
        }

        int days = getDaysInMonth(t.month, t.year);

        if (days == 0)
        {
            cout << "Некорректный месяц. Введите число от 1 до 12\n";
            cin.ignore(10000, '\n');
            continue;
        }

        if (t.day < 1 || t.day > days)
        {
            cout << "В этом месяце максимум " << days << " дней. Повторите ввод\n";
            cin.ignore(10000, '\n');
            continue;
        }

        cin.ignore(10000, '\n');
        break;
    }
    t.id = getNextId(filename);
    t.done = false;

    ofstream file(filename, ios::binary | ios::app); // создаие файла и команда, что нужно записывать в конец байтами
    if (!file)
    {
        cout << "Ошибка открытия файла для записи\n";
        return;
    }
    file.write(reinterpret_cast<const char *>(&t), sizeof(Task)); // сама запись в файл, принимает  reinterpret_cast как адрес байтов из за работы с write, а сайз оф это размер 124 байта.
    // здесь конст стоит так как мы копируем значения и кладем их в файл

    if (!file)
    {
        cout << "Ошибка записи задачи в файл\n";
        return;
    }
    cout << "Задача успешно добавлена!\n";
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