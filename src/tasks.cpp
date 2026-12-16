#include "tasks.h"
#include "dates.h"
#include <QDataStream>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <climits>
#include <map>
#include <stdexcept>

using namespace std;

const unsigned int taskFormat = 0x4B545301; // отметка формата уже записанных задач
const unsigned int maxTitleLength = 512;
const unsigned int maxCategoryLength = 256;
const unsigned int maxDescriptionLength = 4096;
const unsigned int maxTagLength = 128;
const unsigned int maxTags = 32;

// открываем бинарный файл и отличаем отсутствие от ошибки
bool openTaskFile(QFile &file, bool missingOk)
{
    if (file.open(QIODevice::ReadOnly))
    {
        return true;
    }
    QFileInfo info(file.fileName());
    if (info.exists() || info.isSymLink())
    {
        throw runtime_error("Не удалось открыть файл задач");
    }
    if (!missingOk)
    {
        throw runtime_error("Файл не найден");
    }
    return false;
}

// проверяем длину и содержимое строки
bool validText(const string &text, unsigned int maxLength)
{
    if (text.size() > maxLength || text.find('\0') != string::npos)
    {
        return false;
    }
    return !QString::fromStdString(text).trimmed().isEmpty();
}

// проверяем длину перед чтением текста из файла
string readText(QDataStream &input, unsigned int maxLength)
{
    unsigned int length = 0;
    input >> length;
    if (input.status() != QDataStream::Ok || length > maxLength)
    {
        throw runtime_error("Не удалось прочитать файл. Проверьте его содержимое");
    }

    int size = length;
    string text(size, '\0');
    if (size > 0 && input.readRawData(text.data(), size) != size)
    {
        throw runtime_error("Не удалось прочитать файл. Проверьте его содержимое");
    }
    if (text.find('\0') != string::npos || QString::fromStdString(text).toStdString() != text)
    {
        throw runtime_error("В файле есть повреждённая запись");
    }
    return text;
}

// записываем длину и содержимое строки
void writeText(QDataStream &output, const string &text)
{
    unsigned int length = text.size();
    output << length;
    int size = length;
    if (size > 0 && output.writeRawData(text.data(), size) != size)
    {
        throw runtime_error("Не удалось сохранить данные");
    }
}

// проверяем поля задачи перед сохранением
void checkTask(const Task &task)
{
    if (task.title.size() > maxTitleLength)
    {
        throw runtime_error("Слишком длинное название задачи");
    }
    if (!validText(task.title, maxTitleLength))
    {
        throw runtime_error("Введите название задачи");
    }
    if (task.category.size() > maxCategoryLength)
    {
        throw runtime_error("Слишком длинное название категории");
    }
    if (!validText(task.category, maxCategoryLength))
    {
        throw runtime_error("Введите категорию");
    }
    if (task.description.size() > maxDescriptionLength || task.description.find('\0') != string::npos)
    {
        throw runtime_error("Некорректное описание задачи");
    }
    if (task.priority < 1 || task.priority > 3)
    {
        throw runtime_error("Выберите приоритет");
    }
    if (task.repeat < 0 || task.repeat > 4)
    {
        throw runtime_error("Выберите вид повторения");
    }

    QDate date = taskDate(task);
    QTime time(task.hour, task.minute);
    if (task.year < 1 || task.year > 9999 || !date.isValid() || !time.isValid())
    {
        throw runtime_error("Проверьте дату и время задачи");
    }
    if (task.tags.size() > maxTags)
    {
        throw runtime_error("В задаче может быть до 32 тегов");
    }
    for (const string &tag : task.tags)
    {
        if (!validText(tag, maxTagLength))
        {
            throw runtime_error("Некорректный или слишком длинный тег");
        }
    }
}

// читаем одну запись и проверяем её формат
bool readTask(QDataStream &input, Task &task)
{
    if (input.atEnd())
    {
        return false;
    }

    unsigned int format = 0;
    input >> format >> task.id >> task.userId;
    if (input.status() != QDataStream::Ok || format != taskFormat)
    {
        throw runtime_error("Файл задач повреждён или создан другой версией");
    }
    if (task.id <= 0 || task.userId <= 0)
    {
        throw runtime_error("В файле задач есть повреждённая запись");
    }

    task.title = readText(input, maxTitleLength);
    task.description = readText(input, maxDescriptionLength);
    task.category = readText(input, maxCategoryLength);

    unsigned char done = 0; // состояние задачи хранится в одном байте
    unsigned int tagCount = 0;
    input >> task.priority >> task.day >> task.month >> task.year;
    input >> task.hour >> task.minute >> done >> task.repeat >> tagCount;
    if (input.status() != QDataStream::Ok || done > 1 || tagCount > maxTags)
    {
        throw runtime_error("В файле задач есть повреждённая запись");
    }

    task.done = done == 1;
    task.tags.clear();
    for (unsigned int i = 0; i < tagCount; i++)
    {
        task.tags.push_back(readText(input, maxTagLength));
    }
    checkTask(task);
    return true;
}

// записываем поля в установленном бинарном формате
void writeTask(QDataStream &output, const Task &task)
{
    output << taskFormat << task.id << task.userId;
    writeText(output, task.title);
    writeText(output, task.description);
    writeText(output, task.category);

    unsigned char done = task.done;
    unsigned int tagCount = task.tags.size();
    output << task.priority << task.day << task.month << task.year;
    output << task.hour << task.minute << done << task.repeat << tagCount;
    for (const string &tag : task.tags)
    {
        writeText(output, tag);
    }
    if (output.status() != QDataStream::Ok)
    {
        throw runtime_error("Не удалось сохранить задачу");
    }
}

// открываем временный файл для записи
static void openTaskOutput(QSaveFile &file)
{
    if (!file.open(QIODevice::WriteOnly))
    {
        throw runtime_error("Не удалось сохранить задачи");
    }
}

// заменяем файл только после успешного чтения и записи
static void finishTaskOutput(QFile &file, QSaveFile &tempFile)
{
    if (file.isOpen() && file.error() != QFileDevice::NoError)
    {
        throw runtime_error("Не удалось прочитать файл задач");
    }
    file.close();
    if (!tempFile.commit())
    {
        throw runtime_error("Не удалось сохранить задачи");
    }
}

// ищем задачу по id и владельцу
bool findTask(const QString &fileName, int taskId, int userId, Task &task)
{
    if (taskId <= 0)
    {
        throw runtime_error("Введите положительный ID задачи");
    }

    QFile file(fileName);
    openTaskFile(file);
    QDataStream input(&file);
    input.setVersion(QDataStream::Qt_6_0);
    while (readTask(input, task))
    {
        if (task.id == taskId && task.userId == userId)
        {
            return true;
        }
    }
    if (file.error() != QFileDevice::NoError)
    {
        throw runtime_error("Не удалось прочитать файл задач");
    }
    return false;
}

// проверяем совпадение части названия
bool matchTitle(const Task &task, const QString &title)
{
    return QString::fromStdString(task.title).contains(title, Qt::CaseInsensitive);
}

// пока переносим записи во временный файл, находим наибольший ID
void addTask(const QString &fileName, int userId, Task &newTask)
{
    checkTask(newTask);
    if (userId <= 0)
    {
        throw runtime_error("Войдите в учётную запись");
    }

    QFile file(fileName);
    bool hasTasks = openTaskFile(file, true);
    QSaveFile tempFile(fileName);
    openTaskOutput(tempFile);

    QDataStream input(&file);
    QDataStream output(&tempFile);
    // в существующих файлах использована версия Qt 6.0
    input.setVersion(QDataStream::Qt_6_0);
    output.setVersion(QDataStream::Qt_6_0);

    int maxId = 0;
    Task task;
    while (hasTasks && readTask(input, task))
    {
        if (task.id > maxId)
        {
            maxId = task.id;
        }
        writeTask(output, task);
    }
    if (maxId == INT_MAX)
    {
        throw runtime_error("Нельзя создать новую задачу");
    }

    Task savedTask = newTask;
    savedTask.id = maxId + 1;
    savedTask.userId = userId;
    writeTask(output, savedTask);
    finishTaskOutput(file, tempFile);
    newTask.id = savedTask.id;
    newTask.userId = savedTask.userId;
}

// заменяем одну выбранную запись
void editTask(const QString &fileName, int userId, const Task &changedTask)
{
    checkTask(changedTask);
    if (changedTask.userId != userId)
    {
        throw runtime_error("Задача не найдена");
    }

    QFile file(fileName);
    openTaskFile(file);
    QSaveFile tempFile(fileName);
    openTaskOutput(tempFile);
    QDataStream input(&file);
    QDataStream output(&tempFile);
    input.setVersion(QDataStream::Qt_6_0);
    output.setVersion(QDataStream::Qt_6_0);

    int changedCount = 0;
    Task task;
    while (readTask(input, task))
    {
        if (task.id == changedTask.id && task.userId == userId)
        {
            task = changedTask;
            changedCount++;
        }
        writeTask(output, task);
    }
    if (changedCount != 1)
    {
        throw runtime_error("Не удалось определить задачу для изменения");
    }
    finishTaskOutput(file, tempFile);
}

// меняем состояние или переносим срок повторяющейся задачи
void setTaskDone(Task &task, bool done)
{
    if (done && !task.done && task.repeat != 0)
    {
        moveDeadline(task);
        return;
    }
    task.done = done;
}

// обрабатываем выбранные id за один проход по файлу
void changeTasks(const QString &fileName, int userId, const vector<int> &ids, bool deleteTasks)
{
    if (ids.empty())
    {
        throw runtime_error("Выберите задачи");
    }

    QFile file(fileName);
    openTaskFile(file);
    QSaveFile tempFile(fileName);
    openTaskOutput(tempFile);
    QDataStream input(&file);
    QDataStream output(&tempFile);
    input.setVersion(QDataStream::Qt_6_0);
    output.setVersion(QDataStream::Qt_6_0);

    map<int, bool> selectedTasks;
    for (int id : ids)
    {
        selectedTasks[id] = false;
    }

    Task task;
    while (readTask(input, task))
    {
        map<int, bool>::iterator selected = selectedTasks.find(task.id);
        if (task.userId == userId && selected != selectedTasks.end())
        {
            if (selected->second)
            {
                throw runtime_error("В файле повторяется задача");
            }
            selected->second = true;
            if (deleteTasks)
            {
                continue;
            }
            setTaskDone(task, true);
        }
        writeTask(output, task);
    }
    for (const pair<const int, bool> &entry : selectedTasks)
    {
        if (!entry.second)
        {
            throw runtime_error("Некоторые выбранные задачи не найдены");
        }
    }
    finishTaskOutput(file, tempFile);
}

// меняем категорию только у задач владельца
void renameCategory(const QString &fileName, int userId, const string &oldName, const string &newName)
{
    if (newName.size() > maxCategoryLength)
    {
        throw runtime_error("Слишком длинное название категории");
    }
    if (!validText(newName, maxCategoryLength))
    {
        throw runtime_error("Введите новое название категории");
    }

    QFile file(fileName);
    openTaskFile(file);
    QSaveFile tempFile(fileName);
    openTaskOutput(tempFile);
    QDataStream input(&file);
    QDataStream output(&tempFile);
    input.setVersion(QDataStream::Qt_6_0);
    output.setVersion(QDataStream::Qt_6_0);

    bool found = false;
    Task task;
    while (readTask(input, task))
    {
        if (task.userId == userId && task.category == oldName)
        {
            task.category = newName;
            found = true;
        }
        writeTask(output, task);
    }
    if (!found)
    {
        throw runtime_error("Категория не найдена");
    }
    finishTaskOutput(file, tempFile);
}

// собираем уникальные названия категорий
QStringList getCategories(const QString &fileName, int userId)
{
    QFile file(fileName);
    QStringList names;
    if (!openTaskFile(file, true))
    {
        return names;
    }
    QDataStream input(&file);
    input.setVersion(QDataStream::Qt_6_0);

    Task task;
    while (readTask(input, task))
    {
        if (task.userId != userId)
        {
            continue;
        }
        QString name = QString::fromStdString(task.category);
        if (!names.contains(name))
        {
            names.append(name);
        }
    }
    if (file.error() != QFileDevice::NoError)
    {
        throw runtime_error("Не удалось прочитать файл задач");
    }
    names.sort();
    return names;
}
