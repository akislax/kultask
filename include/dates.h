#pragma once
#include <ctime>

class Task;

std::tm currentDateTime();
int taskDate(const Task &task);
long long taskDeadline(const Task &task);
bool validDate(const Task &task);
bool isToday(const Task &task, const std::tm &now);
bool isUpcoming(const Task &task, const std::tm &now);
bool isOverdue(const Task &task, const std::tm &now);
void moveDeadline(Task &task);
