#include "dates.h"
#include "tasks.h"
#include <QTimeZone>
#include <stdexcept>

// собираем дату из отдельных полей
QDate taskDate(const Task &task)
{
    return QDate(task.year, task.month, task.day);
}

// собираем дату и время для сравнения сроков
QDateTime taskDeadline(const Task &task)
{
    // дату и время сравниваем как введённые, без перевода часового пояса
    return QDateTime(taskDate(task), QTime(task.hour, task.minute), QTimeZone::utc());
}

// проверяем срок на сегодня
bool isToday(const Task &task, const QDateTime &now)
{
    return !task.done && taskDate(task) == now.date();
}

// проверяем срок после сегодняшнего дня
bool isUpcoming(const Task &task, const QDateTime &now)
{
    return !task.done && taskDate(task) > now.date();
}

// проверяем просрочку с точностью до минуты
bool isOverdue(const Task &task, const QDateTime &now)
{
    if (task.done)
    {
        return false;
    }

    QDate date = taskDate(task);
    QDate today = now.date();
    if (date != today)
    {
        return date < today;
    }

    QTime deadline(task.hour, task.minute);
    QTime currentMinute(now.time().hour(), now.time().minute());
    return deadline < currentMinute;
}

// переносим срок согласно виду повторения
void moveDeadline(Task &task)
{
    QDate date = taskDate(task);
    if (task.repeat == 1)
    {
        date = date.addDays(1);
    }
    else if (task.repeat == 2)
    {
        date = date.addDays(7);
    }
    else if (task.repeat == 3)
    {
        date = date.addMonths(1);
    }
    else if (task.repeat == 4)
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
