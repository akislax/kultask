#include "task.h"
#include "calendar.h"
#include <QDataStream>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <climits>
#include <stdexcept>

using namespace std;

const unsigned int taskFormat = 0x4B545301; // Отметка формата уже записанных задач.
const unsigned int maxTitleLength = 63;
const unsigned int maxCategoryLength = 31;
const unsigned int maxDescriptionLength = 4096;
const unsigned int maxTagLength = 128;
const unsigned int maxTags = 32;

bool openTaskFile(QFile &file, bool missingOk)
{
    if (file.open(QIODevice::ReadOnly))
    {
        return true;
    }
    QFileInfo info(file.fileName());
    if (!info.exists() && !info.isSymLink())
    {
        if (missingOk)
        {
            return false;
        }
        throw runtime_error("Файл не найден");
    }
    throw runtime_error("Не удалось открыть файл задач");
}

bool validText(const string &text, unsigned int maxLength)
{
    if (text.size() > maxLength || text.find('\0') != string::npos)
    {
        return false;
    }
    return !QString::fromStdString(text).trimmed().isEmpty();
}

// Проверяем длину перед чтением текста из файла.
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

void validateTask(const Task &task)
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
    if (task.repeatType < 0 || task.repeatType > 4)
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

bool readTask(QDataStream &input, Task &task)
{
    if (input.atEnd())
    {
        return false;
    }

    unsigned int format = 0;
    input >> format >> task.id >> task.ownerId;
    if (input.status() != QDataStream::Ok || format != taskFormat)
    {
        throw runtime_error("Файл задач повреждён или создан другой версией");
    }
    if (task.id <= 0 || task.ownerId <= 0)
    {
        throw runtime_error("В файле задач есть повреждённая запись");
    }

    task.title = readText(input, maxTitleLength);
    task.description = readText(input, maxDescriptionLength);
    task.category = readText(input, maxCategoryLength);

    unsigned char done = 0; // Состояние задачи хранится в одном байте.
    unsigned int tagCount = 0;
    input >> task.priority >> task.day >> task.month >> task.year;
    input >> task.hour >> task.minute >> done >> task.repeatType >> tagCount;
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
    validateTask(task);
    return true;
}

void writeTask(QDataStream &output, const Task &task)
{
    output << taskFormat << task.id << task.ownerId;
    writeText(output, task.title);
    writeText(output, task.description);
    writeText(output, task.category);

    unsigned char done = task.done;
    unsigned int tagCount = task.tags.size();
    output << task.priority << task.day << task.month << task.year;
    output << task.hour << task.minute << done << task.repeatType << tagCount;
    for (const string &tag : task.tags)
    {
        writeText(output, tag);
    }
    if (output.status() != QDataStream::Ok)
    {
        throw runtime_error("Не удалось сохранить задачу");
    }
}

static void openTaskOutput(QSaveFile &file)
{
    if (!file.open(QIODevice::WriteOnly))
    {
        throw runtime_error("Не удалось сохранить задачи");
    }
}

static void finishTaskOutput(QFile &file, QSaveFile &tempFile)
{
    file.close();
    if (!tempFile.commit())
    {
        throw runtime_error("Не удалось сохранить задачи");
    }
}

bool findTask(const QString &fileName, int taskId, int ownerId, Task &task)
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
        if (task.id == taskId && task.ownerId == ownerId)
        {
            return true;
        }
    }
    return false;
}

bool matchesTitle(const Task &task, const QString &title)
{
    return QString::fromStdString(task.title).contains(title, Qt::CaseInsensitive);
}

// Пока переносим записи во временный файл, находим наибольший ID.
void saveNewTask(const QString &fileName, int ownerId, Task &newTask)
{
    validateTask(newTask);
    if (ownerId <= 0)
    {
        throw runtime_error("Войдите в учётную запись");
    }

    QFile file(fileName);
    bool hasTasks = openTaskFile(file, true);
    QSaveFile tempFile(fileName);
    openTaskOutput(tempFile);

    QDataStream input(&file), output(&tempFile);
    // В существующих файлах использована версия Qt 6.0.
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

    newTask.id = maxId + 1;
    newTask.ownerId = ownerId;
    writeTask(output, newTask);
    finishTaskOutput(file, tempFile);
}

void saveChanges(const QString &fileName, int ownerId, const Task &changedTask)
{
    validateTask(changedTask);
    if (changedTask.ownerId != ownerId)
    {
        throw runtime_error("Задача не найдена");
    }

    QFile file(fileName);
    openTaskFile(file);
    QSaveFile tempFile(fileName);
    openTaskOutput(tempFile);
    QDataStream input(&file), output(&tempFile);
    input.setVersion(QDataStream::Qt_6_0);
    output.setVersion(QDataStream::Qt_6_0);

    int changedCount = 0;
    Task task;
    while (readTask(input, task))
    {
        if (task.id == changedTask.id && task.ownerId == ownerId)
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

void setTaskDone(Task &task, bool done)
{
    if (done && !task.done && task.repeatType != 0)
    {
        moveTaskDate(task);
        return;
    }
    task.done = done;
}

void changeTasks(const QString &fileName, int ownerId, const vector<int> &ids, bool deleteTasks)
{
    if (ids.empty())
    {
        throw runtime_error("Выберите задачи");
    }

    QFile file(fileName);
    openTaskFile(file);
    QSaveFile tempFile(fileName);
    openTaskOutput(tempFile);
    QDataStream input(&file), output(&tempFile);
    input.setVersion(QDataStream::Qt_6_0);
    output.setVersion(QDataStream::Qt_6_0);

    // По одной отметке для каждого выбранного ID, сами записи читаем по одной.
    vector<bool> found(ids.size(), false);
    Task task;
    while (readTask(input, task))
    {
        bool selected = false;
        if (task.ownerId == ownerId)
        {
            for (size_t i = 0; i < ids.size(); i++)
            {
                if (ids[i] == task.id)
                {
                    if (found[i])
                    {
                        throw runtime_error("В файле повторяется задача");
                    }
                    found[i] = true;
                    selected = true;
                }
            }
        }
        if (selected)
        {
            if (deleteTasks)
            {
                continue;
            }
            setTaskDone(task, true);
        }
        writeTask(output, task);
    }
    for (bool wasFound : found)
    {
        if (!wasFound)
        {
            throw runtime_error("Некоторые выбранные задачи не найдены");
        }
    }
    finishTaskOutput(file, tempFile);
}

void renameCategory(const QString &fileName, int ownerId, const string &oldName, const string &newName)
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
    QDataStream input(&file), output(&tempFile);
    input.setVersion(QDataStream::Qt_6_0);
    output.setVersion(QDataStream::Qt_6_0);

    bool found = false;
    Task task;
    while (readTask(input, task))
    {
        if (task.ownerId == ownerId && task.category == oldName)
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

QStringList getCategories(const QString &fileName, int ownerId)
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
        if (task.ownerId == ownerId)
        {
            QString name = QString::fromStdString(task.category);
            if (!names.contains(name))
            {
                names.append(name);
            }
        }
    }
    names.sort();
    return names;
}
