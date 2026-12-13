#pragma once
#include <QString>
#include <QStringList>
#include <string>
#include <vector>

class QFile;
class QDataStream;

class Task
{
public:
    int id = 0;
    int ownerId = 0;
    std::string title;
    std::string description;
    std::string category;
    int priority = 1;
    int day = 0;
    int month = 0;
    int year = 0;
    int hour = 0;
    int minute = 0;
    bool done = false;
    int repeatType = 0; // 0 — нет, 1 — день, 2 — неделя, 3 — месяц, 4 — год.
    std::vector<std::string> tags;
};

bool openTaskFile(QFile &file, bool missingOk = false);
std::string readText(QDataStream &input, unsigned int maxLength);
void writeText(QDataStream &output, const std::string &text);
bool validText(const std::string &text, unsigned int maxLength);
bool readTask(QDataStream &input, Task &task);
void writeTask(QDataStream &output, const Task &task);
bool findTask(const QString &fileName, int taskId, int ownerId, Task &task);
bool podhoditNazvanie(const Task &task, const QString &title);
void saveNewTask(const QString &fileName, int ownerId, Task &newTask);
void saveChanges(const QString &fileName, int ownerId, const Task &changedTask);
void changeTasks(const QString &fileName, int ownerId, const std::vector<int> &ids, bool deleteTasks);
void renameCategory(const QString &fileName, int ownerId, const std::string &oldName, const std::string &newName);
QStringList getCategories(const QString &fileName, int ownerId);
void proveritZadachu(const Task &task);
void setTaskDone(Task &task, bool done);
