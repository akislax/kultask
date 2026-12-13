#pragma once
#include <QDateTime>

class Task;

QDate taskDate(const Task &task);
QDateTime srokZadachi(const Task &task);
bool naSegodnya(const Task &task, const QDateTime &now);
bool predstoyashaya(const Task &task, const QDateTime &now);
bool prosrochena(const Task &task, const QDateTime &now);
void perenosDaty(Task &task);
