#include "reports.h"
#include "calendar.h"
#include "task.h"
#include <QDataStream>
#include <QFile>
#include <QSaveFile>
#include <algorithm>
#include <stdexcept>

using namespace std;

bool buildCompletedFile(const QString &fileName, const QString &completedFile, int ownerId)
{
    QFile file(fileName);
    openTaskFile(file);

    // Сначала проверяем прежнюю выгрузку, чтобы не затереть файл другого формата.
    QFile previous(completedFile);
    Task task;
    if (openTaskFile(previous, true))
    {
        QDataStream input(&previous);
        input.setVersion(QDataStream::Qt_6_0);
        while (readTask(input, task))
        {
        }
        previous.close();
    }

    QSaveFile tempFile(completedFile);
    if (!tempFile.open(QIODevice::WriteOnly))
    {
        throw runtime_error("Не удалось сохранить выполненные задачи");
    }

    QDataStream input(&file), output(&tempFile);
    input.setVersion(QDataStream::Qt_6_0);
    output.setVersion(QDataStream::Qt_6_0);
    bool found = false;
    while (readTask(input, task))
    {
        if (task.ownerId == ownerId && task.done)
        {
            writeTask(output, task);
            found = true;
        }
    }
    if (!tempFile.commit())
    {
        throw runtime_error("Не удалось сохранить выполненные задачи");
    }
    return found;
}

TaskStatistics countTasks(const QString &fileName, int ownerId)
{
    QFile file(fileName);
    openTaskFile(file);
    QDataStream input(&file);
    input.setVersion(QDataStream::Qt_6_0);

    TaskStatistics stats;
    QDateTime now = QDateTime::currentDateTime();
    Task task;
    while (readTask(input, task))
    {
        if (task.ownerId != ownerId)
        {
            continue;
        }
        stats.total++;
        stats.categories[task.category]++;
        stats.priorities[task.priority - 1]++;
        if (task.done)
        {
            stats.done++;
            continue;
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
    if (field != 1 && field != 2)
    {
        return;
    }
    stable_sort(tasks.begin(), tasks.end(), [field, ascending](const Task &left, const Task &right)
    {
        const Task &first = ascending ? left : right;
        const Task &second = ascending ? right : left;
        if (field == 1)
        {
            return first.priority < second.priority;
        }
        return taskDeadline(first) < taskDeadline(second);
    });
}

bool matchesFilter(const Task &task, int field, const QString &text, int value, const QDateTime &now)
{
    if (field == ByCategory)
    {
        return task.category == text.toStdString();
    }
    if (field == ByTag)
    {
        for (const string &tag : task.tags)
        {
            if (QString::fromStdString(tag).compare(text, Qt::CaseInsensitive) == 0)
            {
                return true;
            }
        }
        return false;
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
