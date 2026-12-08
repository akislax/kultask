#pragma once
#include <string>

void saveCompletedTasks(const std::string &file_name, int owner_id);
void printCompletedTasks(int owner_id);
void printStatistics(const std::string &file_name, int owner_id);
void printSortedTasks(const std::string &file_name, int owner_id);
void printFilteredTasks(const std::string &file_name, int owner_id);
