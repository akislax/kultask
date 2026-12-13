#pragma once
#include <QDateTime>
#include <QString>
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

bool sozdatOtchet(const QString &fileName, const QString &completedFile, int ownerId);
TaskStatistics poschitatZadachi(const QString &fileName, int ownerId);
void sortTasks(std::vector<Task> &tasks, int field, bool ascending);
bool proverkaFiltra(const Task &task, int field, const QString &text, int value, const QDateTime &now);
