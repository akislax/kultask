#include "task.h"
#include <fstream>
#include <iostream>
#include <string>
#include <sstream>
#include <cstring>
#include <cstdio>
#include <climits>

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

bool readNumber(const char * message, int &number)
{
    cout << message;
    string line;
    getline(cin, line);
    stringstream ss(line);
    char extra;
    if (!(ss >> number) || ss >> extra)
    {
        cout << "Некорректное число\n";
        return false;
    }
    return true;
}

// функция нужна для получения нормального ввода от пользователя
// название подсказки, типо Название,  адрес массива куда кладем, и размер массива
void readText(const char *prompt, char *buffer, int bufferSize)
{
    string input;
    while (true)
    {
        cout << prompt;
        if (!getline(cin, input))
        {
            buffer[0] = '\0';
            return;
        }

        if (input.empty() || input.find_first_not_of(" \t") == string::npos)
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

// эту функцию будем использовать и при добавлении и при редактировании
bool readTaskData(Task &t)
{
    readText("Название: ", t.title, sizeof(t.title));
    if (!cin)
    {
        return false;
    }
    readText("Категория: ", t.category, sizeof(t.category));
    if (!cin)
    {
        return false;
    }
    if (!readNumber("Приоритет (1-3): ", t.priority))
    {
        return false;
    }
    if (t.priority < 1 || t.priority > 3)
    {
        cout << "Приоритет должен быть от 1 до 3\n";
        return false;
    }
    if (!readNumber("День: ", t.day))
    {
        return false;
    }
    if (!readNumber("Месяц: ", t.month))
    {
        return false;
    }
    if (!readNumber("Год: ", t.year))
    {
        return false;
    }
    if (t.year < 1 || t.month < 1 || t.month > 12 ||
        t.day < 1 || t.day > getDaysInMonth(t.month, t.year))
    {
        cout << "Некорректная дата\n";
        return false;
    }
    return true;
}

bool checkFile(istream &file)
{
    if (!file)
    {
        cout << "Не удалось открыть файл\n";
        return false;
    }
    file.seekg(0, ios::end);
    streamoff size = file.tellg();
    if (size < 0 || size % sizeof(Task) != 0)
    {
        cout << "Некорректный размер файла\n";
        return false;
    }
    file.seekg(0, ios::beg);
    return bool(file);
}

bool checkRead(istream &file)
{
    if (file.bad() || !file.eof() || file.gcount() != 0)
    {
        cout << "Ошибка чтения файла\n";
        return false;
    }
    return true;
}

int getNextId(const char * filename)
{
    ifstream file(filename, ios::binary);
    if (!checkFile(file))
    {
        return -1;
    }
    Task t;
    int maxId = 0;
    // здесь конста нету так как мы копируем из файла и кладем их в t то есть t меняется
    while (file.read(reinterpret_cast<char *>(&t), sizeof(Task)))
    {
        if (t.id > maxId)
        {
            maxId = t.id;
        }
    }
    if (!checkRead(file) || maxId == INT_MAX)
    {
        return -1;
    }
    return maxId + 1;
}

// отдельная функция чтобы не писать один и тот же вывод в просмотре и поиске
void printTask(const Task &t)
{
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

void addTask(const char * filename, int ownerId)
{
    Task t = {};
    if (!readTaskData(t))
    {
        return;
    }

    ofstream file(filename, ios::binary | ios::app);
    if (!file)
    {
        cout << "Не удалось открыть файл\n";
        return;
    }
    file.close();
    if (!file)
    {
        cout << "Ошибка файла\n";
        return;
    }

    t.id = getNextId(filename);
    if (t.id == -1)
    {
        cout << "Не удалось получить ID\n";
        return;
    }
    t.ownerId = ownerId;
    t.done = false;
    file.open(filename, ios::binary | ios::app);
    file.write(reinterpret_cast<char *>(&t), sizeof(Task));
    file.close();
    if (!file)
    {
        cout << "Ошибка записи задачи\n";
        return;
    }
    cout << "Задача добавлена\n";
}

void printAllTasks(const char * filename, int ownerId)
{
    ifstream file(filename, ios::binary);
    if (!checkFile(file))
    {
        return;
    }
    Task t;
    bool found = false;

    cout << "\n========== Мои задачи ==========\n";

    // а здесь конста нету так как мы перекладываем значения из файла в пустю коробку
    while (file.read(reinterpret_cast<char *>(&t), sizeof(Task)))
    {
        if (t.ownerId == ownerId)
        {
            printTask(t);
            found = true;
        }
    }
    if (!checkRead(file))
    {
        return;
    }
    if (!found)
    {
        cout << "Список задач пуст\n";
    }
}

bool findTask(istream &file, int id, int ownerId, Task &t)
{
    while (file.read(reinterpret_cast<char *>(&t), sizeof(Task)))
    {
        if (t.id == id && t.ownerId == ownerId)
        {
            return true;
        }
    }
    if (checkRead(file))
    {
        cout << "Задача не найдена\n";
    }
    return false;
}

bool readId(int &id)
{
    if (!readNumber("Введите ID задачи: ", id))
    {
        return false;
    }
    if (id <= 0)
    {
        cout << "ID должен быть положительным\n";
        return false;
    }
    return true;
}

void searchTask(const char * filename, int ownerId)
{
    int id;
    if (!readId(id))
    {
        return;
    }
    ifstream file(filename, ios::binary);
    if (!checkFile(file))
    {
        return;
    }
    Task t;
    if (findTask(file, id, ownerId, t))
    {
        printTask(t);
    }
}

bool writeTask(fstream &file, Task &t)
{
    // после чтения указатель находится в конце задачи поэтому возвращаемся к ее началу
    file.seekp(-static_cast<int>(sizeof(Task)), ios::cur);
    file.write(reinterpret_cast<char *>(&t), sizeof(Task));
    file.close();
    if (!file)
    {
        cout << "Ошибка записи задачи\n";
        return false;
    }
    return true;
}

void editTask(const char * filename, int ownerId)
{
    int id;
    if (!readId(id))
    {
        return;
    }
    fstream file(filename, ios::binary | ios::in | ios::out);
    if (!checkFile(file))
    {
        return;
    }
    Task t;
    if (!findTask(file, id, ownerId, t))
    {
        return;
    }
    printTask(t);
    if (!readTaskData(t))
    {
        return;
    }
    if (writeTask(file, t))
    {
        cout << "Задача изменена\n";
    }
}

void changeTaskStatus(const char * filename, int ownerId)
{
    int id;
    if (!readId(id))
    {
        return;
    }
    fstream file(filename, ios::binary | ios::in | ios::out);
    if (!checkFile(file))
    {
        return;
    }
    Task t;
    if (!findTask(file, id, ownerId, t))
    {
        return;
    }
    printTask(t);
    int status;
    if (!readNumber("0 - не выполнена, 1 - выполнена: ", status))
    {
        return;
    }
    if (status != 0 && status != 1)
    {
        cout << "Некорректный статус\n";
        return;
    }
    t.done = status == 1;
    if (writeTask(file, t))
    {
        cout << "Статус изменен\n";
    }
}

void deleteTask(const char * filename, int ownerId)
{
    int id;
    if (!readId(id))
    {
        return;
    }
    ifstream file(filename, ios::binary);
    if (!checkFile(file))
    {
        return;
    }
    Task t;
    if (!findTask(file, id, ownerId, t))
    {
        return;
    }
    printTask(t);
    int answer;
    if (!readNumber("Удалить задачу? 1 - да, 0 - нет: ", answer))
    {
        return;
    }
    if (answer != 1)
    {
        cout << "Удаление отменено\n";
        return;
    }

    // копируем все задачи кроме той которую хотим удалить во временный файл
    string tempName = string(filename) + ".tmp";
    string backupName = string(filename) + ".bak";
    ifstream backup(backupName.c_str(), ios::binary);
    if (backup)
    {
        cout << "Найден резервный файл. Проверьте его перед удалением\n";
        return;
    }
    backup.close();
    ofstream tempFile(tempName.c_str(), ios::binary);
    if (!tempFile)
    {
        cout << "Не удалось создать временный файл\n";
        return;
    }
    file.seekg(0, ios::beg);
    while (file.read(reinterpret_cast<char *>(&t), sizeof(Task)))
    {
        if (t.id != id || t.ownerId != ownerId)
        {
            tempFile.write(reinterpret_cast<char *>(&t), sizeof(Task));
        }
    }
    bool readOk = checkRead(file);
    file.close();
    tempFile.close();
    if (!readOk || !tempFile)
    {
        remove(tempName.c_str());
        cout << "Не удалось скопировать задачи\n";
        return;
    }
    // сначала сохраняем старый файл чтобы не потерять задачи если переименование не получится
    if (rename(filename, backupName.c_str()) != 0)
    {
        remove(tempName.c_str());
        cout << "Не удалось создать резервную копию\n";
        return;
    }
    if (rename(tempName.c_str(), filename) != 0)
    {
        if (rename(backupName.c_str(), filename) != 0)
        {
            cout << "Исходные данные сохранены в " << backupName << '\n';
        }
        cout << "Не удалось заменить файл\n";
        return;
    }
    if (remove(backupName.c_str()) != 0)
    {
        cout << "Не удалось удалить резервный файл\n";
    }
    cout << "Задача удалена\n";
}
