#pragma once
#include <iosfwd>
#include <string>

class Task
{
public:
    int id;
    int owner_id;
    char title[64];
    char category[32];
    int priority;
    int day, month, year;
    unsigned char done; // 0 - не выполнена, 1 - выполнена

    void input();
    void print() const;
};

void checkFile(std::istream &file);
bool readTask(std::istream &file, Task &task);
bool findTask(std::istream &file, int task_id, int owner_id, Task &task);
void writeTask(std::ostream &file, const Task &task);
int getDaysInMonth(int month, int year);
void saveNewTask(const std::string &file_name, int owner_id, Task &new_task);
void saveChanges(const std::string &file_name, int owner_id, Task &changed_task, bool delete_task);

int readNumber(const char *message);
void addTask(const std::string &file_name, int owner_id);
void printAllTasks(const std::string &file_name, int owner_id);
void deleteTask(const std::string &file_name, int owner_id);
void editTask(const std::string &file_name, int owner_id);
void changeTaskStatus(const std::string &file_name, int owner_id);
void searchTask(const std::string &file_name, int owner_id);
