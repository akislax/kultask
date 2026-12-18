#pragma once
#include <string>
#include <vector>

class Task
{
public:
    int id = 0;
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


class ServerConnection;

std::vector<Task> getTasks(ServerConnection *server);
bool findTask(ServerConnection *server, int taskId, Task &task);
void addTask(ServerConnection *server, const Task &task);
void editTask(ServerConnection *server, const Task &task);
void copyTask(ServerConnection *server, int taskId);
void changeTaskStatus(ServerConnection *server, int taskId);
void changeTasks(ServerConnection *server, const std::vector<int> &ids, bool deleteTasks);
void renameCategory(ServerConnection *server, const std::string &oldName, const std::string &newName);
std::vector<std::string> getCategories(const std::vector<Task> &tasks);
void checkTask(const Task &task);
