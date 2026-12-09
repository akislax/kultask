#include "auth.h"
#include "task.h"
#include <QButtonGroup>
#include <QByteArray>
#include <QComboBox>
#include <QDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStringList>
#include <QTableWidget>
#include <QVBoxLayout>
#include <cstring>
#include <exception>
#include <filesystem>
#include <fstream>

using namespace std;

static const QStringList priorities = {"Низкий", "Средний", "Высокий"};
static const QStringList statuses = {"Не выполнена", "Выполнена"};

static QString taskDate(const Task& task)
{
    QString day = QString::number(task.day);
    QString month = QString::number(task.month);
    QString year = QString::number(task.year);

    if (task.day < 10) day = "0" + day;
    if (task.month < 10) month = "0" + month;
    while (year.size() < 4) year = "0" + year;

    return day + "." + month + "." + year;
}

class TaskForm : public QDialog
{
    Task& task;
    QLineEdit title, category, date;
    QComboBox priority, status;

public:
    TaskForm(QWidget* parent, Task& current_task) : QDialog(parent), task(current_task)
    {
        setWindowTitle(task.id == 0 ? "Добавить задачу" : "Изменить задачу");
        title.setText(QString::fromUtf8(task.title));
        category.setText(QString::fromUtf8(task.category));
        date.setPlaceholderText("ДД.ММ.ГГГГ");
        if (task.id != 0) date.setText(taskDate(task));

        priority.addItems(priorities);
        if (task.priority != 0) priority.setCurrentIndex(task.priority - 1);
        status.addItems(statuses);
        status.setCurrentIndex(task.done);

        QPushButton* save = new QPushButton("Сохранить");
        QPushButton* cancel = new QPushButton("Отмена");
        QFormLayout* form = new QFormLayout(this);
        form -> addRow("Название", &title);
        form -> addRow("Категория", &category);
        form -> addRow("Приоритет", &priority);
        form -> addRow("Дата выполнения", &date);
        form -> addRow("Состояние", &status);
        form -> addRow(save, cancel);
        save -> setDefault(true);

        connect(save, &QPushButton::clicked, this, &TaskForm::saveTask);
        connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    }

private:
    void saveTask()
    {
        QByteArray title_text = title.text().toUtf8();
        QByteArray category_text = category.text().toUtf8();
        int title_size = sizeof(task.title);
        int category_size = sizeof(task.category);

        if (title.text().trimmed().isEmpty() || title_text.size() >= title_size)
        {
            QMessageBox::warning(this, "Ошибка", "Некорректное название задачи");
            return;
        }
        if (category.text().trimmed().isEmpty() || category_text.size() >= category_size)
        {
            QMessageBox::warning(this, "Ошибка", "Некорректная категория задачи");
            return;
        }

        QStringList date_parts = date.text().split('.');
        int day = date_parts.value(0).toInt();
        int month = date_parts.value(1).toInt();
        int year = date_parts.value(2).toInt();
        if (date_parts.size() != 3 || year < 1 || day < 1 || day > getDaysInMonth(month, year))
        {
            QMessageBox::warning(this, "Ошибка", "Введите корректную дату ДД.ММ.ГГГГ");
            return;
        }

        memset(task.title, 0, sizeof(task.title));
        memset(task.category, 0, sizeof(task.category));
        memcpy(task.title, title_text.constData(), title_text.size());
        memcpy(task.category, category_text.constData(), category_text.size());
        task.priority = priority.currentIndex() + 1;
        task.day = day;
        task.month = month;
        task.year = year;
        task.done = status.currentIndex();
        accept();
    }
};

class TasksWindow : public QDialog
{
    enum Action {Add = 1, Edit, Remove, ChangeStatus};

    const string file_name = "tasks.dat";
    int owner_id;
    QTableWidget table{0, 6};
    QLabel message;
    QButtonGroup actions;

public:
    TasksWindow(int user_id) : owner_id(user_id)
    {
        setWindowTitle("Kultask — Мои задачи");
        resize(850, 420);
        table.setHorizontalHeaderLabels({"ID", "Название", "Категория", "Приоритет", "Дата выполнения", "Состояние"});
        table.setSelectionBehavior(QAbstractItemView::SelectRows);
        table.setSelectionMode(QAbstractItemView::SingleSelection);
        table.setEditTriggers(QAbstractItemView::NoEditTriggers);

        QPushButton* add = new QPushButton("Добавить");
        QPushButton* edit = new QPushButton("Изменить");
        QPushButton* remove = new QPushButton("Удалить");
        QPushButton* status = new QPushButton("Изменить статус");
        QPushButton* logout = new QPushButton("Выйти из учётной записи");
        QPushButton* exit = new QPushButton("Завершить работу");

        QHBoxLayout* buttons = new QHBoxLayout;
        buttons -> addWidget(add);
        buttons -> addWidget(edit);
        buttons -> addWidget(remove);
        buttons -> addWidget(status);
        buttons -> addWidget(logout);
        buttons -> addWidget(exit);

        QVBoxLayout* layout = new QVBoxLayout(this);
        layout -> addWidget(&table);
        layout -> addWidget(&message);
        layout -> addLayout(buttons);

        actions.addButton(add, Add);
        actions.addButton(edit, Edit);
        actions.addButton(remove, Remove);
        actions.addButton(status, ChangeStatus);

        connect(&actions, &QButtonGroup::idClicked, this, &TasksWindow::changeTask);
        connect(logout, &QPushButton::clicked, this, &QDialog::accept);
        connect(exit, &QPushButton::clicked, this, &QDialog::reject);
        refreshTable("");
    }

private:
    void refreshTable(QString result)
    {
        table.setRowCount(0);
        try
        {
            ifstream input(file_name, ios::binary);
            if (input || filesystem::exists(file_name)) checkFile(input);

            Task task;
            while (input && readTask(input, task))
            {
                if (task.owner_id != owner_id) continue;

                int row = table.rowCount();
                table.insertRow(row);
                QStringList cells = {QString::number(task.id), QString::fromUtf8(task.title),
                                     QString::fromUtf8(task.category), priorities[task.priority - 1],
                                     taskDate(task), statuses[task.done]};
                for (int column = 0; column < cells.size(); column++)
                {
                    table.setItem(row, column, new QTableWidgetItem(cells[column]));
                }
            }
        }
        catch (const exception& error)
        {
            table.setRowCount(0);
            message.setText(QString::fromUtf8(error.what()));
            return;
        }

        table.resizeColumnsToContents();
        if (table.rowCount() == 0)
        {
            if (!result.isEmpty()) result += ". ";
            result += "Список задач пуст";
        }
        message.setText(result);
    }

    void changeTask(int action)
    {
        try
        {
            Task task = {};
            if (action != Add)
            {
                QTableWidgetItem* selected = table.item(table.currentRow(), 0);
                if (selected == nullptr || !selected -> isSelected())
                {
                    message.setText("Выберите задачу");
                    return;
                }

                int task_id = selected -> text().toInt();
                ifstream input(file_name, ios::binary);
                checkFile(input);
                if (!findTask(input, task_id, owner_id, task))
                {
                    refreshTable("Задача не найдена");
                    return;
                }
            }

            if (action == Add || action == Edit)
            {
                TaskForm form(this, task);
                if (form.exec() != QDialog::Accepted)
                {
                    message.setText("Операция отменена");
                    return;
                }
            }

            switch (action)
            {
                case Add:
                    saveNewTask(file_name, owner_id, task);
                    refreshTable("Задача добавлена");
                    break;
                case Edit:
                    saveChanges(file_name, owner_id, task, false);
                    refreshTable("Задача изменена");
                    break;
                case Remove:
                {
                    QMessageBox confirm(QMessageBox::Question, "Удаление",
                                        "Удалить выбранную задачу?", QMessageBox::NoButton, this);
                    QPushButton* yes = confirm.addButton("Да", QMessageBox::YesRole);
                    QPushButton* no = confirm.addButton("Нет", QMessageBox::NoRole);
                    confirm.setDefaultButton(no);
                    confirm.exec();
                    if (confirm.clickedButton() != yes)
                    {
                        message.setText("Операция отменена");
                        return;
                    }

                    saveChanges(file_name, owner_id, task, true);
                    refreshTable("Задача удалена");
                    break;
                }
                case ChangeStatus:
                    task.done = !task.done;
                    saveChanges(file_name, owner_id, task, false);
                    refreshTable("Статус изменён");
                    break;
            }
        }
        catch (const exception& error)
        {
            QMessageBox::warning(this, "Ошибка", QString::fromUtf8(error.what()));
        }
    }
};

class LoginForm : public QDialog
{
    bool registration;
    QLineEdit login, password;

public:
    int owner_id = 0;

    LoginForm(QWidget* parent, bool register_user) : QDialog(parent), registration(register_user)
    {
        setWindowTitle(registration ? "Регистрация" : "Kultask");
        password.setEchoMode(QLineEdit::Password);
        QPushButton* submit = new QPushButton(registration ? "Зарегистрироваться" : "Войти");
        QPushButton* second = new QPushButton(registration ? "Отмена" : "Регистрация");

        QFormLayout* form = new QFormLayout(this);
        form -> addRow("Логин", &login);
        form -> addRow("Пароль", &password);
        form -> addRow(submit, second);
        submit -> setDefault(true);

        connect(submit, &QPushButton::clicked, this, &LoginForm::submitForm);
        if (registration) connect(second, &QPushButton::clicked, this, &QDialog::reject);
        else connect(second, &QPushButton::clicked, this, &LoginForm::openRegistration);
    }

private:
    void submitForm()
    {
        string login_text = login.text().toStdString();
        string password_text = password.text().toStdString();

        try
        {
            if (registration)
            {
                registerUser(login_text, password_text);
                QMessageBox::information(this, "Регистрация", "Учётная запись создана");
            }
            else
            {
                owner_id = loginUser(login_text, password_text);
                if (owner_id == 0)
                {
                    QMessageBox::warning(this, "Вход", "Неверный логин или пароль");
                    password.clear();
                    password.setFocus();
                    return;
                }
            }
            accept();
        }
        catch (const exception& error)
        {
            QMessageBox::warning(this, "Ошибка", QString::fromUtf8(error.what()));
        }
    }

    void openRegistration()
    {
        LoginForm form(this, true);
        form.exec();
    }
};

void showLogin()
{
    while (true)
    {
        LoginForm login(nullptr, false);
        if (login.exec() != QDialog::Accepted || login.owner_id <= 0) return;

        TasksWindow tasks(login.owner_id);
        if (tasks.exec() != QDialog::Accepted) return;
    }
}
