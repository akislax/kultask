#pragma once
#include <string>
#include <vector>

class Task;

extern const std::string COMPLETED_FILE;

bool buildCompletedFile(const std::string &file_name, int owner_id);
void countTasks(const std::string &file_name, int owner_id, int &total, int &done_count);
void sortTasks(std::vector<Task> &tasks, int field, int direction);
void saveCompletedTasks(const std::string &file_name, int owner_id);
void printCompletedTasks(int owner_id);
void printStatistics(const std::string &file_name, int owner_id);
void printSortedTasks(const std::string &file_name, int owner_id);
void printFilteredTasks(const std::string &file_name, int owner_id);
