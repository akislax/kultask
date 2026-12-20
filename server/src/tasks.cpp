#include "tasks.h"
#include "dates.h"
#include "users.h"
#include "auth.h"
#include <QHttpServer>
#include <QHttpServerRequest>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <set>
#include <stdexcept>

using namespace std;

const unsigned int maxTitleLength = 512;
const unsigned int maxCategoryLength = 256;
const unsigned int maxDescriptionLength = 4096;
const unsigned int maxTagLength = 128;
const unsigned int maxTags = 32;

void checkTask(const Task &task)
{
    if (task.title.size() > maxTitleLength)
    {
        throw invalid_argument("Слишком длинное название задачи");
    }
    if (!validText(task.title, maxTitleLength))
    {
        throw invalid_argument("Введите название задачи");
    }
    if (task.category.size() > maxCategoryLength)
    {
        throw invalid_argument("Слишком длинное название категории");
    }
    if (!validText(task.category, maxCategoryLength))
    {
        throw invalid_argument("Введите категорию");
    }
    if (task.description.size() > maxDescriptionLength || task.description.find('\0') != string::npos)
    {
        throw invalid_argument("Некорректное описание задачи");
    }
    if (task.priority < 1 || task.priority > 3)
    {
        throw invalid_argument("Выберите приоритет");
    }
    if (task.repeat < 0 || task.repeat > 4)
    {
        throw invalid_argument("Выберите вид повторения");
    }

    if (!validDate(task) || task.hour < 0 || task.hour > 23 || task.minute < 0 || task.minute > 59)
    {
        throw invalid_argument("Проверьте дату и время задачи");
    }
    if (task.tags.size() > maxTags)
    {
        throw invalid_argument("В задаче может быть до 32 тегов");
    }
    for (const string &tag : task.tags)
    {
        if (!validText(tag, maxTagLength))
        {
            throw invalid_argument("Некорректный или слишком длинный тег");
        }
    }
}

void setTaskDone(Task &task, bool done)
{
    if (done && !task.done && task.repeat != 0)
    {
        moveDeadline(task);
        return;
    }
    task.done = done;
}

static QJsonArray tagsJson(const vector<string> &tags)
{
    QJsonArray values;
    for (const string &tag : tags)
    {
        values.append(QString::fromStdString(tag));
    }
    return values;
}

static vector<string> readTags(const QJsonArray &values)
{
    if (values.size() > 32)
    {
        throw invalid_argument("В задаче может быть до 32 тегов");
    }
    vector<string> tags;
    for (const QJsonValue &value : values)
    {
        if (!value.isString())
        {
            throw invalid_argument("Некорректный тег");
        }
        tags.push_back(value.toString().toStdString());
    }
    return tags;
}

static const string taskSelect =
    "SELECT id, user_id, title, description, category, priority, "
    "EXTRACT(day FROM date)::int, EXTRACT(month FROM date)::int, EXTRACT(year FROM date)::int, "
    "EXTRACT(hour FROM time)::int, EXTRACT(minute FROM time)::int, done, repeat, array_to_json(tags)::text FROM tasks";

static Task readTask(PGresult *result, int row)
{
    Task task;
    task.id = stoi(PQgetvalue(result, row, 0));
    task.userId = stoi(PQgetvalue(result, row, 1));
    task.title = PQgetvalue(result, row, 2);
    task.description = PQgetvalue(result, row, 3);
    task.category = PQgetvalue(result, row, 4);
    task.priority = stoi(PQgetvalue(result, row, 5));
    task.day = stoi(PQgetvalue(result, row, 6));
    task.month = stoi(PQgetvalue(result, row, 7));
    task.year = stoi(PQgetvalue(result, row, 8));
    task.hour = stoi(PQgetvalue(result, row, 9));
    task.minute = stoi(PQgetvalue(result, row, 10));
    task.done = string(PQgetvalue(result, row, 11)) == "t";
    task.repeat = stoi(PQgetvalue(result, row, 12));
    QByteArray tagsText(PQgetvalue(result, row, 13));
    QJsonDocument tags = QJsonDocument::fromJson(tagsText);
    if (!tags.isArray())
    {
        throw runtime_error("Не удалось прочитать теги задачи");
    }
    task.tags = readTags(tags.array());
    checkTask(task);
    return task;
}

static vector<Task> readTasks(PGresult *result)
{
    vector<Task> tasks;
    for (int row = 0; row < PQntuples(result); row++)
    {
        tasks.push_back(readTask(result, row));
    }
    return tasks;
}

vector<Task> getTasks(PGconn *db, int userId)
{
    string sql = taskSelect + " WHERE user_id = $1";
    sql += " ORDER BY id";
    QueryResult result = runQuery(db, sql, {to_string(userId)});
    return readTasks(result.get());
}

bool findTask(PGconn *db, int taskId, int userId, Task &task)
{
    QueryResult result = runQuery(db, taskSelect + " WHERE id = $1 AND user_id = $2", {to_string(taskId), to_string(userId)});
    if (PQntuples(result.get()) == 0)
    {
        return false;
    }
    task = readTask(result.get(), 0);
    return true;
}

static vector<string> taskParams(const Task &task)
{
    string done = "false";
    if (task.done)
    {
        done = "true";
    }
    QJsonDocument tags(tagsJson(task.tags));
    string tagText = tags.toJson(QJsonDocument::Compact).toStdString();
    return {task.title, task.description, task.category, tagText, to_string(task.priority),
        to_string(task.year), to_string(task.month), to_string(task.day), to_string(task.hour),
        to_string(task.minute), done, to_string(task.repeat)};
}

void addTask(PGconn *db, int userId, Task &newTask)
{
    checkTask(newTask);
    vector<string> params = taskParams(newTask);
    params.push_back(to_string(userId));
    QueryResult result = runQuery(db,
        "INSERT INTO tasks (title, description, category, tags, priority, date, time, done, repeat, user_id) "
        "VALUES ($1, $2, $3, ARRAY(SELECT json_array_elements_text($4::json)), $5, make_date($6, $7, $8), make_time($9, $10, 0), $11, $12, $13) RETURNING id", params);
    newTask.id = stoi(PQgetvalue(result.get(), 0, 0));
    newTask.userId = userId;
}

bool editTask(PGconn *db, int userId, const Task &changedTask)
{
    checkTask(changedTask);
    vector<string> params = taskParams(changedTask);
    params.push_back(to_string(changedTask.id));
    params.push_back(to_string(userId));
    QueryResult result = runQuery(db,
        "UPDATE tasks SET title = $1, description = $2, category = $3, tags = ARRAY(SELECT json_array_elements_text($4::json)), priority = $5, "
        "date = make_date($6, $7, $8), time = make_time($9, $10, 0), done = $11, repeat = $12 "
        "WHERE id = $13 AND user_id = $14 RETURNING id", params);
    return PQntuples(result.get()) != 0;
}

bool changeTasks(PGconn *db, int userId, const vector<int> &ids, bool deleteTasks)
{
    if (ids.empty())
    {
        throw invalid_argument("Выберите задачи");
    }

    // единый порядок блокировки строк для массовых операций
    set<int> selectedIds(ids.begin(), ids.end());
    runQuery(db, "BEGIN", {}, PGRES_COMMAND_OK);
    try
    {
        for (int id : selectedIds)
        {
            vector<string> params = {to_string(id), to_string(userId)};
            if (deleteTasks)
            {
                QueryResult result = runQuery(db, "DELETE FROM tasks WHERE id = $1 AND user_id = $2 RETURNING id", params);
                if (PQntuples(result.get()) == 0)
                {
                    PQclear(PQexec(db, "ROLLBACK"));
                    return false;
                }
            }
            else
            {
                QueryResult result = runQuery(db, taskSelect + " WHERE id = $1 AND user_id = $2 FOR UPDATE", params);
                if (PQntuples(result.get()) == 0)
                {
                    PQclear(PQexec(db, "ROLLBACK"));
                    return false;
                }
                Task task = readTask(result.get(), 0);
                setTaskDone(task, true);
                if (!editTask(db, userId, task))
                {
                    PQclear(PQexec(db, "ROLLBACK"));
                    return false;
                }
            }
        }
        runQuery(db, "COMMIT", {}, PGRES_COMMAND_OK);
        return true;
    }
    catch (...)
    {
        // при ошибке отменяем все изменения этой операции
        PQclear(PQexec(db, "ROLLBACK"));
        throw;
    }
}

bool renameCategory(PGconn *db, int userId, const string &oldName, const string &newName)
{
    if (newName.size() > maxCategoryLength)
    {
        throw invalid_argument("Слишком длинное название категории");
    }
    if (!validText(newName, maxCategoryLength))
    {
        throw invalid_argument("Введите новое название категории");
    }

    QueryResult result = runQuery(db, "UPDATE tasks SET category = $1 WHERE user_id = $2 AND category = $3 RETURNING id", {newName, to_string(userId), oldName});
    return PQntuples(result.get()) != 0;
}


using StatusCode = QHttpServerResponse::StatusCode;

static QJsonObject taskJson(const Task &task)
{
    QJsonArray tags = tagsJson(task.tags);
    return {{"id", task.id}, {"title", QString::fromStdString(task.title)},
        {"description", QString::fromStdString(task.description)}, {"category", QString::fromStdString(task.category)},
        {"priority", task.priority}, {"day", task.day}, {"month", task.month}, {"year", task.year},
        {"hour", task.hour}, {"minute", task.minute}, {"done", task.done}, {"repeat", task.repeat}, {"tags", tags}};
}

static Task readTaskJson(const QJsonObject &body)
{
    if (!body.value("title").isString() || !body.value("description").isString() ||
        !body.value("category").isString() || !body.value("tags").isArray() || !body.value("done").isBool())
    {
        throw invalid_argument("Некорректные данные задачи");
    }

    Task task;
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
    task.tags = readTags(body.value("tags").toArray());
    checkTask(task);
    return task;
}

static QHttpServerResponse taskRequest(PGconn *db, const QHttpServerRequest &request, const QString &action)
{
    if (request.body().size() > maxBodySize)
    {
        return jsonResponse({{"error", "request_too_large"}}, StatusCode::PayloadTooLarge);
    }

    int userId = sessionUser(request);
    if (userId == 0)
    {
        return jsonResponse({{"error", "invalid_session"}}, StatusCode::Unauthorized);
    }

    try
    {
        if (!ensureDatabase(db))
        {
            return jsonResponse({{"error", "service_unavailable"}}, StatusCode::ServiceUnavailable);
        }
        if (action == "list")
        {
            QJsonArray tasks;
            for (const Task &task : getTasks(db, userId))
            {
                tasks.append(taskJson(task));
            }
            return jsonResponse({{"tasks", tasks}});
        }

        QJsonObject body;
        if (!readObject(request, body))
        {
            return jsonResponse({{"error", "invalid_input"}}, StatusCode::BadRequest);
        }

        if (action == "add")
        {
            Task task = readTaskJson(body);
            bool done = task.done;
            task.done = false;
            setTaskDone(task, done);
            addTask(db, userId, task);
            return jsonResponse({{"id", task.id}});
        }
        if (action == "remove" || action == "complete")
        {
            if (!body.value("ids").isArray())
            {
                throw invalid_argument("Выберите задачи");
            }
            QJsonArray values = body.value("ids").toArray();
            if (values.isEmpty() || values.size() > 1000)
            {
                throw invalid_argument("Выберите от 1 до 1000 задач");
            }
            vector<int> ids;
            for (const QJsonValue &value : values)
            {
                int id = value.toInt(0);
                if (id <= 0)
                {
                    throw invalid_argument("Некорректная задача");
                }
                ids.push_back(id);
            }
            if (!changeTasks(db, userId, ids, action == "remove"))
            {
                return jsonResponse({{"error", "not_found"}}, StatusCode::NotFound);
            }
            return jsonResponse({{"status", "ok"}});
        }
        if (action == "rename")
        {
            if (!body.value("oldName").isString() || !body.value("newName").isString())
            {
                throw invalid_argument("Некорректная категория");
            }
            string oldName = body.value("oldName").toString().toStdString();
            string newName = body.value("newName").toString().toStdString();
            if (!validText(oldName, 256) || !validText(newName, 256))
            {
                throw invalid_argument("Некорректная категория");
            }
            if (!renameCategory(db, userId, oldName, newName))
            {
                return jsonResponse({{"error", "not_found"}}, StatusCode::NotFound);
            }
            return jsonResponse({{"status", "ok"}});
        }

        int id = body.value("id").toInt(0);
        if (id <= 0)
        {
            throw invalid_argument("Некорректная задача");
        }
        Task task;
        if (!findTask(db, id, userId, task))
        {
            return jsonResponse({{"error", "not_found"}}, StatusCode::NotFound);
        }
        if (action == "get")
        {
            return jsonResponse({{"task", taskJson(task)}});
        }
        if (action == "copy")
        {
            addTask(db, userId, task);
            return jsonResponse({{"id", task.id}});
        }
        if (action == "status")
        {
            setTaskDone(task, !task.done);
        }
        else if (action == "edit")
        {
            Task changed = readTaskJson(body);
            changed.id = task.id;
            bool done = changed.done;
            changed.done = task.done;
            setTaskDone(changed, done);
            task = changed;
        }
        else
        {
            return jsonResponse({{"error", "not_found"}}, StatusCode::NotFound);
        }
        if (!editTask(db, userId, task))
        {
            return jsonResponse({{"error", "not_found"}}, StatusCode::NotFound);
        }
        return jsonResponse({{"status", "ok"}});
    }
    catch (const invalid_argument &error)
    {
        return jsonResponse({{"error", "invalid_input"}, {"message", QString::fromUtf8(error.what())}}, StatusCode::BadRequest);
    }
    catch (const exception &)
    {
        return jsonResponse({{"error", "service_unavailable"}}, StatusCode::ServiceUnavailable);
    }
}

bool addTaskRoutes(QHttpServer &server, PGconn *db)
{
    bool listAdded = server.route("/tasks", QHttpServerRequest::Method::Get, [db](const QHttpServerRequest &request)
    {
        return taskRequest(db, request, "list");
    });
    bool operationsAdded = server.route("/tasks/<arg>", QHttpServerRequest::Method::Post, [db](const QString &action, const QHttpServerRequest &request)
    {
        if (action != "get" && action != "add" && action != "edit" && action != "copy" &&
            action != "status" && action != "remove" && action != "complete" && action != "rename")
        {
            return jsonResponse({{"error", "not_found"}}, StatusCode::NotFound);
        }
        return taskRequest(db, request, action);
    });
    return listAdded && operationsAdded;
}
