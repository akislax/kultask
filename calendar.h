#pragma once
#include <QDateTime>

class Task;

QDate taskDate(const Task &task);
QDateTime taskDeadline(const Task &task);
bool isToday(const Task &task, const QDateTime &now);
bool isUpcoming(const Task &task, const QDateTime &now);
bool isOverdue(const Task &task, const QDateTime &now);
void moveTaskDate(Task &task);
