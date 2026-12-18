#include "tasks.h"
#include "dates.h"
#include "users.h"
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

void setTaskDone(Task &task, bool done)
{
    if (done && !task.done && task.repeat != 0)
    {
        moveDeadline(task);
        return;
    }
    task.done = done;
}

// кавычки и обратные слеши экранируются по правилам массива PostgreSQL
static string writeTags(const vector<string> &tags)
{
    string text = "{";
    for (const string &tag : tags)
    {
        if (text.size() > 1)
        {
            text += ',';
        }
        text += '"';
        for (char symbol : tag)
        {
            if (symbol == '"' || symbol == '\\')
            {
                text += '\\';
            }
            text += symbol;
        }
        text += '"';
    }
    text += '}';
    return text;
}

static vector<string> readTags(const string &text)
{
    vector<string> tags;
    if (text == "{}")
    {
        return tags;
    }

    string tag;
    bool quoted = false;
    for (size_t i = 1; i + 1 < text.size(); i++)
    {
        char symbol = text[i];
        if (symbol == '\\')
        {
            i++;
            tag += text[i];
        }
        else if (symbol == '"')
        {
            quoted = !quoted;
        }
        else if (symbol == ',' && !quoted)
        {
            tags.push_back(tag);
            tag.clear();
        }
        else
        {
            tag += symbol;
        }
    }
    tags.push_back(tag);
    return tags;
}

static const string taskSelect =
    "SELECT id, user_id, title, description, category, priority, "
    "EXTRACT(day FROM date)::int, EXTRACT(month FROM date)::int, EXTRACT(year FROM date)::int, "
    "EXTRACT(hour FROM time)::int, EXTRACT(minute FROM time)::int, done, repeat, tags FROM tasks";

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
    task.tags = readTags(PQgetvalue(result, row, 13));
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

vector<Task> getTasks(PGconn *db, int userId, bool completedOnly)
{
    string sql = taskSelect + " WHERE user_id = $1";
    if (completedOnly)
    {
        sql += " AND done = true";
    }
    sql += " ORDER BY id";
    QueryResult result = runQuery(db, sql, {to_string(userId)});
    return readTasks(result.get());
}

vector<Task> searchTasks(PGconn *db, int userId, const string &title, bool byTag, const string &tag)
{
    string sql = taskSelect + " WHERE user_id = $1 AND strpos(lower(title), lower($2)) > 0";
    if (byTag)
    {
        sql += " AND EXISTS (SELECT 1 FROM unnest(tags) AS tag(value) WHERE lower(tag.value) = lower($3))";
        QueryResult result = runQuery(db, sql + " ORDER BY id", {to_string(userId), title, tag});
        return readTasks(result.get());
    }
    QueryResult result = runQuery(db, sql + " ORDER BY id", {to_string(userId), title});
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
    return {task.title, task.description, task.category, writeTags(task.tags), to_string(task.priority),
        to_string(task.year), to_string(task.month), to_string(task.day), to_string(task.hour),
        to_string(task.minute), task.done ? "true" : "false", to_string(task.repeat)};
}

void addTask(PGconn *db, int userId, Task &newTask)
{
    checkTask(newTask);
    vector<string> params = taskParams(newTask);
    params.push_back(to_string(userId));
    QueryResult result = runQuery(db,
        "INSERT INTO tasks (title, description, category, tags, priority, date, time, done, repeat, user_id) "
        "VALUES ($1, $2, $3, $4, $5, make_date($6, $7, $8), make_time($9, $10, 0), $11, $12, $13) RETURNING id", params);
    newTask.id = stoi(PQgetvalue(result.get(), 0, 0));
    newTask.userId = userId;
}

void editTask(PGconn *db, int userId, const Task &changedTask)
{
    checkTask(changedTask);
    vector<string> params = taskParams(changedTask);
    params.push_back(to_string(changedTask.id));
    params.push_back(to_string(userId));
    QueryResult result = runQuery(db,
        "UPDATE tasks SET title = $1, description = $2, category = $3, tags = $4, priority = $5, "
        "date = make_date($6, $7, $8), time = make_time($9, $10, 0), done = $11, repeat = $12 "
        "WHERE id = $13 AND user_id = $14 RETURNING id", params);
    if (PQntuples(result.get()) == 0)
    {
        throw runtime_error("Задача не найдена");
    }
}

void changeTasks(PGconn *db, int userId, const vector<int> &ids, bool deleteTasks)
{
    if (ids.empty())
    {
        throw runtime_error("Выберите задачи");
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
                    throw runtime_error("Некоторые выбранные задачи не найдены");
                }
            }
            else
            {
                QueryResult result = runQuery(db, taskSelect + " WHERE id = $1 AND user_id = $2 FOR UPDATE", params);
                if (PQntuples(result.get()) == 0)
                {
                    throw runtime_error("Некоторые выбранные задачи не найдены");
                }
                Task task = readTask(result.get(), 0);
                setTaskDone(task, true);
                editTask(db, userId, task);
            }
        }
        runQuery(db, "COMMIT", {}, PGRES_COMMAND_OK);
    }
    catch (...)
    {
        // при ошибке отменяем все изменения этой операции
        runQuery(db, "ROLLBACK", {}, PGRES_COMMAND_OK);
        throw;
    }
}

void renameCategory(PGconn *db, int userId, const string &oldName, const string &newName)
{
    if (newName.size() > maxCategoryLength)
    {
        throw runtime_error("Слишком длинное название категории");
    }
    if (!validText(newName, maxCategoryLength))
    {
        throw runtime_error("Введите новое название категории");
    }

    QueryResult result = runQuery(db, "UPDATE tasks SET category = $1 WHERE user_id = $2 AND category = $3 RETURNING id", {newName, to_string(userId), oldName});
    if (PQntuples(result.get()) == 0)
    {
        throw runtime_error("Категория не найдена");
    }
}

vector<string> getCategories(PGconn *db, int userId)
{
    QueryResult result = runQuery(db, "SELECT DISTINCT category FROM tasks WHERE user_id = $1 ORDER BY category", {to_string(userId)});
    vector<string> names;
    for (int row = 0; row < PQntuples(result.get()); row++)
    {
        names.push_back(PQgetvalue(result.get(), row, 0));
    }
    return names;
}
