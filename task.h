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
void writeTask(std::ostream &file, const Task &task);

int readNumber(const char *message);
void addTask(const std::string &file_name, int owner_id);
void printAllTasks(const std::string &file_name, int owner_id);
void deleteTask(const std::string &file_name, int owner_id);
void editTask(const std::string &file_name, int owner_id);
void changeTaskStatus(const std::string &file_name, int owner_id);
void searchTask(const std::string &file_name, int owner_id);
