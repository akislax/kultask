#include "reports.h"
#include "dates.h"
#include "tasks.h"
#include <QDataStream>
#include <QFile>
#include <QSaveFile>
#include <algorithm>
#include <stdexcept>

using namespace std;

// заменяем выборку текущего пользователя во втором файле
bool createReport(const QString &fileName, const QString &completedFile, int userId)
{
    QFile tasksFile(fileName);
    QFile oldReportFile(completedFile);
    openTaskFile(tasksFile);
    const bool hasOldReport = openTaskFile(oldReportFile, true);

    QSaveFile tempFile(completedFile);
    if (!tempFile.open(QIODevice::WriteOnly))
    {
        throw runtime_error("Не удалось сохранить выполненные задачи");
    }

    QDataStream taskInput(&tasksFile);
    QDataStream reportInput(&oldReportFile);
    QDataStream output(&tempFile);
    taskInput.setVersion(QDataStream::Qt_6_0);
    reportInput.setVersion(QDataStream::Qt_6_0);
    output.setVersion(QDataStream::Qt_6_0);
    Task task;
    while (hasOldReport && readTask(reportInput, task))
    {
        if (task.userId != userId)
        {
            writeTask(output, task);
        }
    }

    bool hasDoneTasks = false;
    while (readTask(taskInput, task))
    {
        if (task.userId == userId && task.done)
        {
            writeTask(output, task);
            hasDoneTasks = true;
        }
    }

    bool tasksReadError = tasksFile.error() != QFileDevice::NoError;
    bool reportReadError = hasOldReport && oldReportFile.error() != QFileDevice::NoError;
    if (tasksReadError || reportReadError)
    {
        throw runtime_error("Не удалось прочитать файл задач");
    }
    tasksFile.close();
    oldReportFile.close();
    if (!tempFile.commit())
    {
        throw runtime_error("Не удалось сохранить выполненные задачи");
    }
    return hasDoneTasks;
}

// считаем показатели по задачам владельца
TaskStatistics countTasks(const QString &fileName, int userId)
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
        if (task.userId != userId)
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
    if (file.error() != QFileDevice::NoError)
    {
        throw runtime_error("Не удалось прочитать файл задач");
    }
    return stats;
}

// упорядочиваем только результаты для показа
void sortTasks(vector<Task> &tasks, int field, bool ascending)
{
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
        QDateTime firstDeadline = taskDeadline(first);
        QDateTime secondDeadline = taskDeadline(second);
        if (ascending)
        {
            return firstDeadline < secondDeadline;
        }
        return firstDeadline > secondDeadline;
    });
}

// проверяем соответствие выбранному фильтру
bool matchFilter(const Task &task, int field, const QString &text, int value, const QDateTime &now)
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
