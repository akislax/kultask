#pragma once

struct Task
{
    int id;
    int ownerId;
    char title[64];
    char category[32];
    int priority;
    int day, month, year;
    bool done;
};

int getDaysInMonth(int month, int year);
int getNextId(const char * filename);
void readText(const char *prompt, char *buffer, int bufferSize);
void addTask(const char * filename, int ownerId);
void printAllTasks(const char * filename, int ownerId);
void deleteTask(const char * filename, int ownerId);
void editTask(const char * filename, int ownerId);
void changeTaskStatus(const char * filename, int ownerId);
void searchTask(const char * filename, int ownerId);
