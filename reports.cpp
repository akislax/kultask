#include "reports.h"
#include "calendar.h"
#include "task.h"
#include <QDataStream>
#include <QFile>
#include <QSaveFile>
#include <algorithm>
#include <stdexcept>

using namespace std;

bool sozdatOtchet(const QString &fileName, const QString &completedFile, int ownerId)
{
    QFile tasks(fileName);
    QFile oldReportFile(completedFile);
    openTaskFile(tasks);
    const bool hasOldReport = openTaskFile(oldReportFile, true);

    QSaveFile tempFile(completedFile);
    if (!tempFile.open(QIODevice::WriteOnly))
    {
        throw runtime_error("Не удалось сохранить выполненные задачи");
    }

    QDataStream taskInput(&tasks);
    QDataStream reportInput(&oldReportFile);
    QDataStream output(&tempFile);
    taskInput.setVersion(QDataStream::Qt_6_0);
    reportInput.setVersion(QDataStream::Qt_6_0);
    output.setVersion(QDataStream::Qt_6_0);
    Task task;
    while (hasOldReport && readTask(reportInput, task))
    {
        if (task.ownerId != ownerId)
        {
            writeTask(output, task);
        }
    }

    bool hasDoneTasks = false;
    while (readTask(taskInput, task))
    {
        if (task.ownerId == ownerId && task.done)
        {
            writeTask(output, task);
            hasDoneTasks = true;
        }
    }

    if (tasks.error() != QFileDevice::NoError ||
        (hasOldReport && oldReportFile.error() != QFileDevice::NoError))
    {
        throw runtime_error("Не удалось прочитать файл задач");
    }
    tasks.close();
    oldReportFile.close();
    if (!tempFile.commit())
    {
        throw runtime_error("Не удалось сохранить выполненные задачи");
    }
    return hasDoneTasks;
}

TaskStatistics poschitatZadachi(const QString &fileName, int ownerId)
{
    TaskStatistics stats;
    QFile file(fileName);
    openTaskFile(file);
    QDataStream input(&file);
    input.setVersion(QDataStream::Qt_6_0);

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
        }
        if (naSegodnya(task, now))
        {
            stats.today++;
        }
        if (predstoyashaya(task, now))
        {
            stats.upcoming++;
        }
        if (prosrochena(task, now))
        {
            stats.overdue++;
        }
    }
    if (file.error() != QFileDevice::NoError)
    {
        throw runtime_error("Не удалось прочитать файл задач");
    }
    return stats;
}

void sortTasks(vector<Task> &tasks, int field, bool ascending)
{
    if (field != 1 && field != 2)
    {
        return;
    }
    if (field == 1)
    {
        stable_sort(tasks.begin(), tasks.end(), [ascending](const Task &a, const Task &b)
        {
            if (ascending)
            {
                return a.priority < b.priority;
            }
            return a.priority > b.priority;
        });
        return;
    }
    stable_sort(tasks.begin(), tasks.end(), [ascending](const Task &a, const Task &b)
    {
        QDateTime deadlineA = srokZadachi(a);
        QDateTime deadlineB = srokZadachi(b);
        if (ascending)
        {
            return deadlineA < deadlineB;
        }
        return deadlineA > deadlineB;
    });
}

bool proverkaFiltra(const Task &task, int field, const QString &text, int value, const QDateTime &now)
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
        return naSegodnya(task, now);
    }
    if (field == Upcoming)
    {
        return predstoyashaya(task, now);
    }
    if (field == Overdue)
    {
        return prosrochena(task, now);
    }
    return true;
}
