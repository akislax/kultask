#pragma once
#include "tasks.h"
#include <QComboBox>
#include <QDateEdit>
#include <QDialog>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QTimeEdit>

extern const QStringList priorities;
extern const QStringList statuses;
extern const QStringList repeats;

class TaskForm : public QDialog
{
    Task &task;
    QLineEdit title, tags;
    QPlainTextEdit description;
    QComboBox category, priority, status, repeat;
    QDateEdit date;
    QTimeEdit time;

public:
    TaskForm(QWidget *parent, Task &currentTask, const std::vector<std::string> &categories);

private:
    void saveTask();
};
