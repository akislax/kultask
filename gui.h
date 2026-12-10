#pragma once
#include "task.h"
#include <QComboBox>
#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QTableWidget>
#include <QVBoxLayout>
#include <string>

class TaskForm : public QDialog
{
    Task& task;
    QLineEdit title, category, date;
    QComboBox priority, status;

public:
    TaskForm(QWidget* parent, Task& current_task);

private:
    void saveTask();
};

class TasksWindow : public QDialog
{
    const std::string file_name = "tasks.dat";
    int owner_id;
    QTableWidget table;
    QLabel message;
    QLineEdit search_input, category_input;
    QComboBox sort_field, sort_direction, filter_field, filter_value;
    int search_id = 0;
    int sort_by = 0;
    int sort_order = 1;
    int filter_by = 0;
    int filter_number = 0;
    QString filter_category;

public:
    TasksWindow(int user_id);

private:
    void addViewControls(QVBoxLayout* layout);
    void searchById();
    void applySort();
    void chooseFilter(int field);
    void applyFilter();
    void resetView();
    void refreshTable(QString result);
    void saveCompleted();
    void showCompleted();
    void showStatistics();

    bool selectedTask(Task& task);
    void addTask();
    void editTask();
    void deleteTask();
    void changeStatus();
};

class LoginForm : public QDialog
{
    bool registration;
    QLineEdit login, password;

public:
    int owner_id = 0;

    LoginForm(QWidget* parent, bool register_user);

private:
    void submitForm();
    void openRegistration();
};

void showLogin();
