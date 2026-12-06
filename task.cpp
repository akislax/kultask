#include "task.h"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <stdexcept>
#include <climits>

using namespace std;

// количество дней в месяце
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
        return 28;
    }
    if (month == 4 || month == 6 || month == 9 || month == 11)
    {
        return 30;
    }
    return 31;
}

// проверяем что введено именно число
int readNumber(const char *message)
{
    cout << message;
    int number;
    string remaining_text;

    if (!(cin >> number))
    {
        cin.clear();
        getline(cin, remaining_text);
        throw runtime_error("Некорректное число");
    }

    getline(cin, remaining_text);
    for (char symbol : remaining_text)
    {
        if (symbol != ' ' && symbol != '\t' && symbol != '\r')
        {
            throw runtime_error("Некорректное число");
        }
    }
    return number;
}

// ввод текста и проверка его длины
void readText(const char *message, char *text, unsigned int text_size)
{
    cout << message;
    string input;
    if (!getline(cin, input))
    {
        throw runtime_error("Ввод прерван");
    }
    bool empty = true;
    for (char symbol : input)
    {
        if (symbol == '\0')
        {
            throw runtime_error("Некорректный текст");
        }
        if (symbol != ' ' && symbol != '\t')
        {
            empty = false;
        }
    }
    if (empty)
    {
        throw runtime_error("Поле не может быть пустым");
    }
    if (input.length() >= text_size)
    {
        throw runtime_error("Слишком длинный текст");
    }
    for (unsigned int i = 0; i < input.length(); i++)
    {
        text[i] = input[i];
    }
    text[input.length()] = '\0';
}

// ввод данных при добавлении и редактировании
void Task::input()
{
    readText("Название: ", title, sizeof(title));
    readText("Категория: ", category, sizeof(category));
    priority = readNumber("Приоритет (1 - низкий, 2 - средний, 3 - высокий): ");
    if (priority < 1 || priority > 3)
    {
        throw runtime_error("Приоритет должен быть от 1 до 3");
    }
    day = readNumber("День: ");
    month = readNumber("Месяц: ");
    year = readNumber("Год: ");
    if (year < 1 || day < 1 || day > getDaysInMonth(month, year))
    {
        throw runtime_error("Некорректная дата");
    }
    int status = readNumber("0 - не выполнена, 1 - выполнена: ");
    if (status != 0 && status != 1)
    {
        throw runtime_error("Некорректный статус");
    }
    done = status;
}

// вывод одной задачи
void Task::print() const
{
    cout << id << ". " << title << " | " << category << " | приоритет: ";
    if (priority == 1)
    {
        cout << "низкий";
    }
    else if (priority == 2)
    {
        cout << "средний";
    }
    else
    {
        cout << "высокий";
    }
    cout << " | до " << day << "." << month << "." << year;
    if (done)
    {
        cout << " | Выполнена\n";
    }
    else
    {
        cout << " | Не выполнена\n";
    }
}

// проверяем открытие файла
void checkFile(istream &file)
{
    if (!file)
    {
        throw runtime_error("Не удалось открыть файл задач");
    }
    file.exceptions(ios::badbit); // при ошибке чтения сработает catch
}

// проверяем что в массиве есть текст и конец строки
bool validText(const char *text, int text_size)
{
    bool has_text = false;
    for (int i = 0; i < text_size; i++)
    {
        if (text[i] == '\0')
        {
            return has_text;
        }
        if (text[i] != ' ' && text[i] != '\t')
        {
            has_text = true;
        }
    }
    return false;
}

// читаем одну задачу
bool readTask(istream &file, Task &task)
{
    file.read((char *)&task, sizeof(Task));
    if (file)
    {
        if (task.id <= 0 || task.owner_id < 0 || task.priority < 1 || task.priority > 3 || task.year < 1 || task.day < 1 || task.day > getDaysInMonth(task.month, task.year) || task.done > 1)
        {
            throw runtime_error("Некорректные данные в файле задач");
        }
        if (!validText(task.title, sizeof(task.title)) || !validText(task.category, sizeof(task.category)))
        {
            throw runtime_error("Некорректный текст в файле задач");
        }
        return true;
    }
    if (file.gcount() != 0)
    {
        throw runtime_error("Файл поврежден");
    }
    return false;
}

// записываем одну задачу
void writeTask(ostream &file, const Task &task)
{
    file.write((const char *)&task, sizeof(Task));
}

// поиск своей задачи по ID
bool findTask(istream &file, int task_id, int owner_id, Task &task)
{
    if (task_id <= 0)
    {
        throw runtime_error("ID должен быть положительным");
    }
    while (readTask(file, task))
    {
        if (task.id == task_id && task.owner_id == owner_id)
        {
            return true;
        }
    }
    cout << "Задача не найдена\n";
    return false;
}

// восстанавливаем файл если программа закрылась во время замены
void checkBackup(const string &file_name)
{
    string backup_name = file_name + ".bak";
    if (!filesystem::exists(backup_name))
    {
        return;
    }
    if (!filesystem::exists(file_name))
    {
        filesystem::rename(backup_name, file_name);
        return;
    }
    // новый файл уже записан, проверяем его перед удалением копии
    ifstream file(file_name, ios::binary);
    checkFile(file);
    Task task;
    while (readTask(file, task))
    {
    }
    file.close();
    filesystem::remove(backup_name);
}

// заменяем исходный файл только после успешной записи временного
void replaceFile(const string &file_name)
{
    string temp_name = file_name + ".tmp";
    string backup_name = file_name + ".bak";
    if (!filesystem::exists(file_name))
    {
        filesystem::rename(temp_name, file_name);
        return;
    }
    filesystem::rename(file_name, backup_name);
    try
    {
        filesystem::rename(temp_name, file_name);
    }
    catch (const runtime_error &)
    {
        filesystem::rename(backup_name, file_name);
        throw;
    }
    // если копию не удалось удалить, проверим ее при следующей операции
    try
    {
        filesystem::remove(backup_name);
    }
    catch (const runtime_error &)
    {
        cout << "Не удалось удалить резервный файл\n";
    }
}

// добавление новой задачи
void addTask(const string &file_name, int owner_id)
{
    checkBackup(file_name);
    Task new_task = {};
    new_task.input();
    if (readNumber("Сохранить задачу? 1 - да, 0 - нет: ") != 1)
    {
        cout << "Добавление отменено\n";
        return;
    }

    ofstream temp_file(file_name + ".tmp", ios::binary);
    if (!temp_file)
    {
        throw runtime_error("Не удалось создать временный файл");
    }
    int max_id = 0;
    if (filesystem::exists(file_name))
    {
        ifstream file(file_name, ios::binary);
        checkFile(file);
        Task task;
        // копируем задачи и ищем максимальный ID
        while (readTask(file, task))
        {
            if (task.id > max_id)
            {
                max_id = task.id;
            }
            writeTask(temp_file, task);
        }
    }
    if (max_id == INT_MAX)
    {
        throw runtime_error("Нельзя создать новый ID");
    }
    new_task.id = max_id + 1;
    new_task.owner_id = owner_id;
    writeTask(temp_file, new_task);
    temp_file.close();
    if (!temp_file)
    {
        throw runtime_error("Ошибка записи задачи");
    }
    replaceFile(file_name);
    cout << "Задача добавлена\n";
}

// вывод своих задач
void printAllTasks(const string &file_name, int owner_id)
{
    checkBackup(file_name);
    ifstream file(file_name, ios::binary);
    checkFile(file);
    Task task;
    bool found = false;
    cout << "\n Мои задачи \n";
    while (readTask(file, task))
    {
        if (task.owner_id == owner_id)
        {
            task.print();
            found = true;
        }
    }
    if (!found)
    {
        cout << "Список задач пуст\n";
    }
}

void searchTask(const string &file_name, int owner_id)
{
    checkBackup(file_name);
    int task_id = readNumber("Введите ID задачи: ");
    ifstream file(file_name, ios::binary);
    checkFile(file);
    Task task;
    if (findTask(file, task_id, owner_id, task))
    {
        task.print();
    }
}

// записываем задачи заново, меняем только выбранную
void saveChanges(const string &file_name, int owner_id, Task &changed_task, bool delete_task)
{
    ifstream file(file_name, ios::binary);
    checkFile(file);
    string temp_name = file_name + ".tmp";
    ofstream temp_file(temp_name, ios::binary);
    if (!temp_file)
    {
        throw runtime_error("Не удалось создать временный файл");
    }

    Task task;
    int changed_count = 0;
    while (readTask(file, task))
    {
        if (task.id == changed_task.id && task.owner_id == owner_id)
        {
            changed_count++;
            if (delete_task)
            {
                continue;
            }
            task = changed_task;
        }
        writeTask(temp_file, task);
    }
    file.close();
    temp_file.close();
    if (!temp_file)
    {
        throw runtime_error("Ошибка записи временного файла");
    }
    if (changed_count != 1)
    {
        throw runtime_error("Ошибка ID задачи в файле");
    }
    replaceFile(file_name);
}

void editTask(const string &file_name, int owner_id)
{
    checkBackup(file_name);
    int task_id = readNumber("Введите ID задачи: ");
    ifstream file(file_name, ios::binary);
    checkFile(file);
    Task task;
    if (!findTask(file, task_id, owner_id, task))
    {
        return;
    }
    file.close();
    task.print();
    task.input();
    if (readNumber("Сохранить изменения? 1 - да, 0 - нет: ") != 1)
    {
        cout << "Редактирование отменено\n";
        return;
    }
    saveChanges(file_name, owner_id, task, false);
    cout << "Задача изменена\n";
}

void changeTaskStatus(const string &file_name, int owner_id)
{
    checkBackup(file_name);
    int task_id = readNumber("Введите ID задачи: ");
    ifstream file(file_name, ios::binary);
    checkFile(file);
    Task task;
    if (!findTask(file, task_id, owner_id, task))
    {
        return;
    }
    file.close();
    task.print();
    int status = readNumber("0 - не выполнена, 1 - выполнена: ");
    if (status != 0 && status != 1)
    {
        throw runtime_error("Некорректный статус");
    }
    task.done = status;
    saveChanges(file_name, owner_id, task, false);
    cout << "Статус изменен\n";
}

void deleteTask(const string &file_name, int owner_id)
{
    checkBackup(file_name);
    int task_id = readNumber("Введите ID задачи: ");
    ifstream file(file_name, ios::binary);
    checkFile(file);
    Task task;
    if (!findTask(file, task_id, owner_id, task))
    {
        return;
    }
    file.close();
    task.print();
    int answer = readNumber("Удалить задачу? 1 - да, 0 - нет: ");
    if (answer != 1)
    {
        cout << "Удаление отменено\n";
        return;
    }
    saveChanges(file_name, owner_id, task, true);
    cout << "Задача удалена\n";
}
