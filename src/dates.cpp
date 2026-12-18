#include "dates.h"
#include "tasks.h"
#include <stdexcept>

static int daysInMonth(int year, int month)
{
    const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool leapYear = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    if (month == 2 && leapYear)
    {
        return 29;
    }
    return days[month - 1];
}

std::tm currentDateTime()
{
    std::time_t seconds = std::time(nullptr);
    std::tm *now = std::localtime(&seconds);
    if (!now)
    {
        throw std::runtime_error("Не удалось определить текущую дату");
    }
    return *now;
}

int taskDate(const Task &task)
{
    return task.year * 10000 + task.month * 100 + task.day;
}

long long taskDeadline(const Task &task)
{
    // число вида ггггммддччмм для сравнения сроков
    return static_cast<long long>(taskDate(task)) * 10000 + task.hour * 100 + task.minute;
}

static int currentDate(const std::tm &now)
{
    return (now.tm_year + 1900) * 10000 + (now.tm_mon + 1) * 100 + now.tm_mday;
}

bool validDate(const Task &task)
{
    if (task.year < 1 || task.year > 9999 || task.month < 1 || task.month > 12)
    {
        return false;
    }
    return task.day >= 1 && task.day <= daysInMonth(task.year, task.month);
}

bool isToday(const Task &task, const std::tm &now)
{
    return !task.done && taskDate(task) == currentDate(now);
}

bool isUpcoming(const Task &task, const std::tm &now)
{
    return !task.done && taskDate(task) > currentDate(now);
}

bool isOverdue(const Task &task, const std::tm &now)
{
    long long currentMinute = static_cast<long long>(currentDate(now)) * 10000 + now.tm_hour * 100 + now.tm_min;
    return !task.done && taskDeadline(task) < currentMinute;
}

void moveDeadline(Task &task)
{
    Task next = task;
    if (task.repeat == 1 || task.repeat == 2)
    {
        int days = 1;
        if (task.repeat == 2)
        {
            days = 7;
        }
        for (int i = 0; i < days; i++)
        {
            next.day++;
            if (next.day > daysInMonth(next.year, next.month))
            {
                next.day = 1;
                next.month++;
            }
            if (next.month > 12)
            {
                next.month = 1;
                next.year++;
            }
        }
    }
    else if (task.repeat == 3)
    {
        next.month++;
        if (next.month > 12)
        {
            next.month = 1;
            next.year++;
        }
    }
    else if (task.repeat == 4)
    {
        next.year++;
    }

    // при переносе месяца или года выбираем последний допустимый день
    int lastDay = daysInMonth(next.year, next.month);
    if (next.day > lastDay)
    {
        next.day = lastDay;
    }
    if (!validDate(next))
    {
        throw std::runtime_error("Следующий срок задачи выходит за пределы календаря");
    }

    task.year = next.year;
    task.month = next.month;
    task.day = next.day;
}
