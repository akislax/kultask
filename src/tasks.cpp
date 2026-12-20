#include "tasks.h"
#include "dates.h"
#include "users.h"
#include <set>
#include <QJsonArray>
#include <QJsonObject>
#include <stdexcept>

using namespace std;

const unsigned int maxTitleLength = 512;
const unsigned int maxCategoryLength = 256;
const unsigned int maxDescriptionLength = 4096;
const unsigned int maxTagLength = 128;
const unsigned int maxTags = 32;

static bool validText(const string &text, unsigned int maxLength)
{
    if (text.size() > maxLength || text.find('\0') != string::npos)
    {
        return false;
    }
    QString value = QString::fromStdString(text);
    return !value.trimmed().isEmpty();
}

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

    if (!validDate(task) || task.hour < 0 || task.hour > 23 || task.minute < 0 || task.minute > 59)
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

static QJsonObject taskJson(const Task &task)
{
    QJsonArray tags;
    for (const string &tag : task.tags)
    {
        tags.append(QString::fromStdString(tag));
    }
    return {{"id", task.id}, {"title", QString::fromStdString(task.title)},
        {"description", QString::fromStdString(task.description)}, {"category", QString::fromStdString(task.category)},
        {"priority", task.priority}, {"day", task.day}, {"month", task.month}, {"year", task.year},
        {"hour", task.hour}, {"minute", task.minute}, {"done", task.done}, {"repeat", task.repeat}, {"tags", tags}};
}

static Task readTask(const QJsonObject &body)
{
    if (!body.value("title").isString() || !body.value("description").isString() ||
        !body.value("category").isString() || !body.value("tags").isArray() || !body.value("done").isBool())
    {
        throw runtime_error("Получены некорректные данные задачи");
    }
    Task task;
    task.id = body.value("id").toInt(0);
    task.title = body.value("title").toString().toStdString();
    task.description = body.value("description").toString().toStdString();
    task.category = body.value("category").toString().toStdString();
    task.priority = body.value("priority").toInt(-1);
    task.day = body.value("day").toInt(-1);
    task.month = body.value("month").toInt(-1);
    task.year = body.value("year").toInt(-1);
    task.hour = body.value("hour").toInt(-1);
    task.minute = body.value("minute").toInt(-1);
    task.repeat = body.value("repeat").toInt(-1);
    task.done = body.value("done").toBool();
    QJsonArray tags = body.value("tags").toArray();
    for (const QJsonValue &tag : tags)
    {
        if (!tag.isString())
        {
            throw runtime_error("Получены некорректные данные задачи");
        }
        task.tags.push_back(tag.toString().toStdString());
    }
    if (task.id <= 0)
    {
        throw runtime_error("Получены некорректные данные задачи");
    }
    checkTask(task);
    return task;
}

vector<Task> getTasks(ServerConnection *server)
{
    QJsonObject result = server->request("/tasks", {}, false);
    if (!result.value("tasks").isArray())
    {
        throw runtime_error("Получен некорректный список задач");
    }
    vector<Task> tasks;
    QJsonArray values = result.value("tasks").toArray();
    for (const QJsonValue &value : values)
    {
        tasks.push_back(readTask(value.toObject()));
    }
    return tasks;
}

bool findTask(ServerConnection *server, int taskId, Task &task)
{
    QJsonObject result;
    try
    {
        result = server->request("/tasks/get", {{"id", taskId}});
    }
    catch (const out_of_range &)
    {
        return false;
    }
    task = readTask(result.value("task").toObject());
    return task.id == taskId;
}

void addTask(ServerConnection *server, const Task &task)
{
    server->request("/tasks/add", taskJson(task));
}

void editTask(ServerConnection *server, const Task &task)
{
    server->request("/tasks/edit", taskJson(task));
}

void copyTask(ServerConnection *server, int taskId)
{
    server->request("/tasks/copy", {{"id", taskId}});
}

void changeTaskStatus(ServerConnection *server, int taskId)
{
    server->request("/tasks/status", {{"id", taskId}});
}

void changeTasks(ServerConnection *server, const vector<int> &ids, bool deleteTasks)
{
    if (ids.empty() || ids.size() > 1000)
    {
        throw runtime_error("Выберите от 1 до 1000 задач");
    }
    QJsonArray values;
    for (int id : ids)
    {
        values.append(id);
    }
    if (deleteTasks)
    {
        server->request("/tasks/remove", {{"ids", values}});
    }
    else
    {
        server->request("/tasks/complete", {{"ids", values}});
    }
}

void renameCategory(ServerConnection *server, const string &oldName, const string &newName)
{
    server->request("/tasks/rename", {{"oldName", QString::fromStdString(oldName)}, {"newName", QString::fromStdString(newName)}});
}

vector<string> getCategories(const vector<Task> &tasks)
{
    set<string> names;
    for (const Task &task : tasks)
    {
        names.insert(task.category);
    }
    vector<string> categories;
    for (const string &name : names)
    {
        categories.push_back(name);
    }
    return categories;
}
