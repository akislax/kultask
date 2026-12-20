#include "reports.h"
#include "dates.h"
#include "tasks.h"
#include <algorithm>

using namespace std;

TaskStatistics countTasks(const vector<Task> &tasks)
{
    TaskStatistics stats;
    const tm now = currentDateTime();
    for (const Task &task : tasks)
    {
        stats.total++;
        stats.categories[task.category]++;
        if (task.priority >= 1 && task.priority <= 3)
        {
            stats.priorities[task.priority - 1]++;
        }
        if (task.done)
        {
            stats.done++;
        }
        if (isToday(task, now))
        {
            stats.today++;
        }
        if (isUpcoming(task, now))
        {
            stats.upcoming++;
        }
        if (isOverdue(task, now))
        {
            stats.overdue++;
        }
    }
    return stats;
}

void sortTasks(vector<Task> &tasks, int field, bool ascending)
{
    if (field == 0)
    {
        if (!ascending)
        {
            reverse(tasks.begin(), tasks.end());
        }
        return;
    }
    if (field != 1 && field != 2)
    {
        return;
    }
    if (field == 1)
    {
        stable_sort(tasks.begin(), tasks.end(), [ascending](const Task &first, const Task &second)
        {
            if (ascending)
            {
                return first.priority < second.priority;
            }
            return first.priority > second.priority;
        });
        return;
    }
    stable_sort(tasks.begin(), tasks.end(), [ascending](const Task &first, const Task &second)
    {
        long long firstDeadline = taskDeadline(first);
        long long secondDeadline = taskDeadline(second);
        if (ascending)
        {
            return firstDeadline < secondDeadline;
        }
        return firstDeadline > secondDeadline;
    });
}

bool matchFilter(const Task &task, int field, const string &text, int value, const tm &now)
{
    if (field == ByCategory)
    {
        return task.category == text;
    }
    if (field == ByPriority)
    {
        return task.priority == value + 1;
    }
    if (field == ByStatus)
    {
        return task.done == (value == 1);
    }
    if (field == Today)
    {
        return isToday(task, now);
    }
    if (field == Upcoming)
    {
        return isUpcoming(task, now);
    }
    if (field == Overdue)
    {
        return isOverdue(task, now);
    }
    return true;
}
