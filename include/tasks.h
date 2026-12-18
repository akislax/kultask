#pragma once
#include <libpq-fe.h>
#include <string>
#include <vector>

class Task
{
public:
    int id = 0;
    int userId = 0; // id владельца
    std::string title;
    std::string description;
    std::string category;
    int priority = 1;
    int day = 0;
    int month = 0;
    int year = 0;
    int hour = 0;
    int minute = 0;
    bool done = false;
    int repeat = 0; // 0 — нет, 1 — день, 2 — неделя, 3 — месяц, 4 — год
    std::vector<std::string> tags;
};

std::vector<Task> getTasks(PGconn *db, int userId, bool completedOnly = false);
std::vector<Task> searchTasks(PGconn *db, int userId, const std::string &title, bool byTag, const std::string &tag);
bool findTask(PGconn *db, int taskId, int userId, Task &task);
void addTask(PGconn *db, int userId, Task &newTask);
void editTask(PGconn *db, int userId, const Task &changedTask);
void changeTasks(PGconn *db, int userId, const std::vector<int> &ids, bool deleteTasks);
void renameCategory(PGconn *db, int userId, const std::string &oldName, const std::string &newName);
std::vector<std::string> getCategories(PGconn *db, int userId);
void checkTask(const Task &task);
void setTaskDone(Task &task, bool done);
