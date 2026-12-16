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

class TasksWindow : public QDialog
{
    enum Action { Add, Edit, Copy, ChangeStatus, CompleteSelected, Remove };
    enum Tab { TasksTab, CalendarTab, CompletedTab, StatisticsTab, AccountTab };

    QString fileName, completedFile, usersFile;
    int userId;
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
    TasksWindow(const QString &dataDir, const QString &login, int currentUserId);

private:
    void addTasksTab();
    void addCalendarTab();
    void addCompletedTab();
    void addStatisticsTab();
    void addAccountTab();
    void changeTab(int tab);
    void resetView();
    void chooseFilter(int field);
    void showTasks(QString result);
    void updateTaskButtons();
    void addTaskFromForm();
    void handleTaskAction(int action);
    void renameTaskCategory();
    void showCalendar();
    void showCompleted(const QString &result);
    void saveCompleted();
    void showStatistics();
    void editLogin();
    void editPassword();
    void deleteAccount();
};
