#include "calendar.h"
#include "task.h"
#include <QTimeZone>
#include <stdexcept>

QDate taskDate(const Task &task)
{
    return QDate(task.year, task.month, task.day);
}

QDateTime srokZadachi(const Task &task)
{
    // Дату и время сравниваем как введённые, без перевода часового пояса.
    return QDateTime(taskDate(task), QTime(task.hour, task.minute), QTimeZone::utc());
}

bool naSegodnya(const Task &task, const QDateTime &now)
{
    return !task.done && taskDate(task) == now.date();
}

bool predstoyashaya(const Task &task, const QDateTime &now)
{
    return !task.done && taskDate(task) > now.date();
}

bool prosrochena(const Task &task, const QDateTime &now)
{
    if (task.done)
    {
        return false;
    }

    QDate date = taskDate(task);
    QDate today = now.date();
    if (date < today)
    {
        return true;
    }
    if (date > today)
    {
        return false;
    }

    QTime deadline(task.hour, task.minute);
    QTime currentMinute(now.time().hour(), now.time().minute());
    return deadline < currentMinute;
}

void perenosDaty(Task &task)
{
    QDate date = taskDate(task);
    if (task.repeatType == 1)
    {
        date = date.addDays(1);
    }
    else if (task.repeatType == 2)
    {
        date = date.addDays(7);
    }
    else if (task.repeatType == 3)
    {
        date = date.addMonths(1);
    }
    else if (task.repeatType == 4)
    {
        date = date.addYears(1);
    }

    if (!date.isValid() || date.year() > 9999)
    {
        throw std::runtime_error("Следующий срок задачи выходит за пределы календаря");
    }

    task.year = date.year();
    task.month = date.month();
    task.day = date.day();
}
