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

bool validDate(const Task &task)
{
    if (task.year < 1 || task.year > 9999 || task.month < 1 || task.month > 12)
    {
        return false;
    }
    return task.day >= 1 && task.day <= daysInMonth(task.year, task.month);
}

void moveDeadline(Task &task)
{
    if (!validDate(task))
    {
        throw std::invalid_argument("Некорректная исходная дата задачи");
    }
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
        throw std::invalid_argument("Следующий срок задачи выходит за пределы календаря");
    }

    task.year = next.year;
    task.month = next.month;
    task.day = next.day;
}
