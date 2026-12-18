#pragma once
#include <libpq-fe.h>
#include <ctime>
#include <map>
#include <string>
#include <vector>

class Task;

enum TaskFilter { AllTasks, ByCategory, ByTag, ByPriority, ByStatus, Today, Upcoming, Overdue };

struct TaskStatistics
{
    int total = 0;
    int done = 0;
    int overdue = 0;
    int today = 0;
    int upcoming = 0;
    std::map<std::string, int> categories;
    int priorities[3] = {};
};

TaskStatistics countTasks(PGconn *db, int userId);
void sortTasks(std::vector<Task> &tasks, int field, bool ascending);
bool matchFilter(const Task &task, int field, const std::string &text, int value, const std::tm &now);
