#pragma once
#include <QButtonGroup>
#include <QCalendarWidget>
#include <QComboBox>
#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QTableWidget>
#include <QTabWidget>
#include "tasks.h"
class ServerConnection;

class TasksWindow : public QDialog
{
    enum Action { Add, Edit, Copy, ChangeStatus, CompleteSelected, Remove };
    enum Tab { TasksTab, CalendarTab, CompletedTab, StatisticsTab, AccountTab };

    ServerConnection *server;
    std::vector<Task> allTasks;
    QString loginName;
    QString taskLoadError;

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
    TasksWindow(ServerConnection *connection, const QString &login);

private:
    void addTasksTab();
    void addCalendarTab();
    void addCompletedTab();
    void addStatisticsTab();
    void addAccountTab();
    void changeTab(int tab);
    bool sessionEnded();
    void logout();
    void resetView();
    void chooseFilter(int field);
    void showTasks(QString result);
    void updateTaskButtons();
    void addTaskFromForm();
    void handleTaskAction(int action);
    void renameTaskCategory();
    void showCalendar();
    void showCompleted();
    void showStatistics();
    void editLogin();
    void editPassword();
    void deleteAccount();
};
