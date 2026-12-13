#pragma once
#include "task.h"
#include <QButtonGroup>
#include <QCalendarWidget>
#include <QComboBox>
#include <QDateEdit>
#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QTableWidget>
#include <QTabWidget>
#include <QTimeEdit>

class QApplication;

class TaskForm : public QDialog
{
    Task &task;
    QLineEdit title, tags;
    QPlainTextEdit description;
    QComboBox category, priority, status, repeat;
    QDateEdit date;
    QTimeEdit time;

public:
    TaskForm(QWidget *parent, Task &currentTask, const QStringList &categories);

private:
    void saveTask();
};

class TasksWindow : public QDialog
{
    enum Action { Add, Edit, Copy, ChangeStatus, CompleteSelected, Remove };
    enum Tab { TasksTab, CalendarTab, CompletedTab, StatisticsTab, AccountTab };

    QString fileName, completedFile, usersFile;
    int ownerId;
    QString loginName;

    QTabWidget tabs;
    QTableWidget table, completedTable;
    QListWidget calendarList;
    QLabel message, calendarMessage, completedMessage, statistics, accountLogin;
    QLabel currentDateLabel, calendarCount, nearestTask;
    QComboBox sortField, sortDirection, filterField, filterValue;
    QLineEdit searchInput;
    QCalendarWidget calendar;
    QButtonGroup actions;

public:
    TasksWindow(const QString &dataDir, const QString &login, int userId);

private:
    void addTasksTab();
    void addCalendarTab();
    void addCompletedTab();
    void addStatisticsTab();
    void addAccountTab();
    void changeTab(int tab);
    void resetView();
    void chooseFilter(int field);
    void obnovitTablicu(QString result);
    void updateTaskButtons();
    void addTask();
    void changeTask(int action);
    void renameTaskCategory();
    void showCalendar();
    void showCompleted(const QString &result);
    void saveCompleted();
    void pokazatStatistiku();
    void editLogin();
    void editPassword();
    void deleteAccount();
};

class LoginForm : public QDialog
{
    const QString usersFile;
    bool registration;
    QLineEdit login, password;

public:
    int ownerId = 0;
    QString loginName;

    LoginForm(QWidget *parent, bool isRegistration, const QString &fileName);

private:
    void submitForm();
    void openRegistration();
};

void applyTheme(QApplication &app);
void showLogin(const QString &dataDir);
