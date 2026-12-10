#include "gui.h"
#include "auth.h"
#include "reports.h"
#include <QFormLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QPushButton>
#include <QStringList>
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

static void prepareTable(QTableWidget& table)
{
    table.setColumnCount(6);
    table.setHorizontalHeaderLabels({"ID", "Название", "Категория", "Приоритет", "Дата выполнения", "Состояние"});
    table.setSelectionBehavior(QAbstractItemView::SelectRows);
    table.setSelectionMode(QAbstractItemView::SingleSelection);
    table.setEditTriggers(QAbstractItemView::NoEditTriggers);
    table.setAlternatingRowColors(true);
    table.verticalHeader() -> hide();
    table.horizontalHeader() -> setSectionResizeMode(QHeaderView::ResizeToContents);
    table.horizontalHeader() -> setSectionResizeMode(1, QHeaderView::Stretch);
}

static void addTaskRow(QTableWidget& table, const Task& task)
{
    int row = table.rowCount();
    table.insertRow(row);
    table.setItem(row, 0, new QTableWidgetItem(QString::number(task.id)));
    table.setItem(row, 1, new QTableWidgetItem(task.title));
    table.setItem(row, 2, new QTableWidgetItem(task.category));
    table.setItem(row, 3, new QTableWidgetItem(priorities[task.priority - 1]));
    table.setItem(row, 4, new QTableWidgetItem(taskDate(task)));
    table.setItem(row, 5, new QTableWidgetItem(statuses[task.done]));
}

TaskForm::TaskForm(QWidget* parent, Task& current_task) : QDialog(parent), task(current_task)
{
    if (task.id == 0) setWindowTitle("Добавить задачу");
    else setWindowTitle("Изменить задачу");
    title.setText(task.title);
    category.setText(task.category);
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

void TaskForm::saveTask()
{
    string title_text = title.text().toStdString();
    string category_text = category.text().toStdString();

    if (title.text().trimmed().isEmpty() || title_text.size() >= sizeof(task.title))
    {
        QMessageBox::warning(this, "Ошибка", "Некорректное название задачи");
        return;
    }
    if (category.text().trimmed().isEmpty() || category_text.size() >= sizeof(task.category))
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
    title_text.copy(task.title, title_text.size());
    category_text.copy(task.category, category_text.size());
    task.priority = priority.currentIndex() + 1;
    task.day = day;
    task.month = month;
    task.year = year;
    task.done = status.currentIndex();
    accept();
}

TasksWindow::TasksWindow(int user_id) : owner_id(user_id)
{
    setWindowTitle("Kultask — Мои задачи");
    resize(980, 600);
    prepareTable(table);

    QPushButton* add = new QPushButton("Добавить");
    QPushButton* edit = new QPushButton("Изменить");
    QPushButton* remove = new QPushButton("Удалить");
    QPushButton* status = new QPushButton("Изменить статус");
    QPushButton* logout = new QPushButton("Выйти из учётной записи");
    QPushButton* exit = new QPushButton("Завершить работу");

    QLabel* title = new QLabel("Мои задачи");
    QHBoxLayout* header = new QHBoxLayout;
    header -> addWidget(title);
    header -> addStretch();
    header -> addWidget(logout);
    header -> addWidget(exit);

    QGroupBox* controls = new QGroupBox("Поиск, сортировка и фильтры");
    QVBoxLayout* controls_layout = new QVBoxLayout(controls);
    addViewControls(controls_layout);

    QHBoxLayout* buttons = new QHBoxLayout;
    buttons -> addWidget(add);
    buttons -> addWidget(edit);
    buttons -> addWidget(remove);
    buttons -> addWidget(status);
    buttons -> addStretch();

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout -> setContentsMargins(16, 16, 16, 16);
    layout -> setSpacing(10);
    layout -> addLayout(header);
    layout -> addWidget(controls);
    layout -> addLayout(buttons);
    layout -> addWidget(&table);
    layout -> addWidget(&message);

    QPushButton* save_completed = new QPushButton("Сформировать второй файл");
    QPushButton* show_completed = new QPushButton("Просмотреть второй файл");
    QPushButton* statistics = new QPushButton("Статистика");
    QHBoxLayout* report_buttons = new QHBoxLayout;
    report_buttons -> addWidget(save_completed);
    report_buttons -> addWidget(show_completed);
    report_buttons -> addWidget(statistics);
    report_buttons -> addStretch();
    layout -> addLayout(report_buttons);

    connect(add, &QPushButton::clicked, this, &TasksWindow::addTask);
    connect(edit, &QPushButton::clicked, this, &TasksWindow::editTask);
    connect(remove, &QPushButton::clicked, this, &TasksWindow::deleteTask);
    connect(status, &QPushButton::clicked, this, &TasksWindow::changeStatus);
    connect(logout, &QPushButton::clicked, this, &QDialog::accept);
    connect(exit, &QPushButton::clicked, this, &QDialog::reject);
    connect(save_completed, &QPushButton::clicked, this, &TasksWindow::saveCompleted);
    connect(show_completed, &QPushButton::clicked, this, &TasksWindow::showCompleted);
    connect(statistics, &QPushButton::clicked, this, &TasksWindow::showStatistics);
    refreshTable("");
}

void TasksWindow::addViewControls(QVBoxLayout* layout)
{
    search_input.setPlaceholderText("ID задачи");
    QPushButton* search = new QPushButton("Найти");
    QHBoxLayout* search_line = new QHBoxLayout;
    search_line -> addWidget(&search_input);
    search_line -> addWidget(search);
    layout -> addLayout(search_line);
    connect(search, &QPushButton::clicked, this, &TasksWindow::searchById);

    sort_field.addItems({"Приоритет", "Дата выполнения"});
    sort_direction.addItems({"По возрастанию", "По убыванию"});
    QPushButton* sort = new QPushButton("Применить");
    QHBoxLayout* sort_line = new QHBoxLayout;
    sort_line -> addWidget(new QLabel("Сортировка"));
    sort_line -> addWidget(&sort_field);
    sort_line -> addWidget(&sort_direction);
    sort_line -> addWidget(sort);
    layout -> addLayout(sort_line);
    connect(sort, &QPushButton::clicked, this, &TasksWindow::applySort);

    filter_field.addItems({"Категория", "Приоритет", "Состояние"});
    category_input.setPlaceholderText("Введите категорию");
    QPushButton* filter = new QPushButton("Применить");
    QPushButton* reset = new QPushButton("Сбросить");
    QHBoxLayout* filter_line = new QHBoxLayout;
    filter_line -> addWidget(new QLabel("Фильтр"));
    filter_line -> addWidget(&filter_field);
    filter_line -> addWidget(&category_input);
    filter_line -> addWidget(&filter_value);
    filter_line -> addWidget(filter);
    filter_line -> addWidget(reset);
    layout -> addLayout(filter_line);
    connect(&filter_field, &QComboBox::currentIndexChanged, this, &TasksWindow::chooseFilter);
    connect(filter, &QPushButton::clicked, this, &TasksWindow::applyFilter);
    connect(reset, &QPushButton::clicked, this, &TasksWindow::resetView);
    chooseFilter(0);
}

void TasksWindow::searchById()
{
    int task_id = search_input.text().toInt();
    if (task_id <= 0)
    {
        message.setText("Введите положительный ID задачи");
        return;
    }

    search_id = task_id;
    filter_by = 0;
    refreshTable("");
}

void TasksWindow::applySort()
{
    sort_by = sort_field.currentIndex() + 1;
    sort_order = sort_direction.currentIndex() + 1;
    refreshTable("");
}

void TasksWindow::chooseFilter(int field)
{
    category_input.setVisible(field == 0);
    filter_value.setVisible(field != 0);
    filter_value.clear();
    if (field == 1) filter_value.addItems(priorities);
    if (field == 2) filter_value.addItems(statuses);
}

void TasksWindow::applyFilter()
{
    int field = filter_field.currentIndex() + 1;
    if (field == 1 && category_input.text().trimmed().isEmpty())
    {
        message.setText("Категория не может быть пустой");
        return;
    }

    filter_by = field;
    filter_category = category_input.text();
    filter_number = filter_value.currentIndex();
    search_id = 0;
    search_input.clear();
    refreshTable("");
}

void TasksWindow::resetView()
{
    search_id = 0;
    sort_by = 0;
    filter_by = 0;
    search_input.clear();
    category_input.clear();
    sort_field.setCurrentIndex(0);
    sort_direction.setCurrentIndex(0);
    filter_field.setCurrentIndex(0);
    refreshTable("");
}

void TasksWindow::refreshTable(QString result)
{
    table.setRowCount(0);
    try
    {
        ifstream input(file_name, ios::binary);
        if (input || filesystem::exists(file_name)) checkFile(input);

        Task task;
        if (search_id != 0)
        {
            if (input && findTask(input, search_id, owner_id, task))
            {
                addTaskRow(table, task);
                message.setText(result);
            }
            else
            {
                if (!result.isEmpty()) result += ". ";
                message.setText(result + "Задача не найдена");
            }
            return;
        }

        vector<Task> tasks;
        while (input && readTask(input, task))
        {
            if (task.owner_id != owner_id) continue;
            if (filter_by == 1 && filter_category != task.category) continue;
            if (filter_by == 2 && task.priority != filter_number + 1) continue;
            if (filter_by == 3 && task.done != filter_number) continue;

            if (sort_by == 0) addTaskRow(table, task);
            else tasks.push_back(task);
        }
        if (sort_by != 0)
        {
            sortTasks(tasks, sort_by, sort_order);
            for (const Task& sorted_task : tasks) addTaskRow(table, sorted_task);
        }
    }
    catch (const exception& error)
    {
        table.setRowCount(0);
        message.setText(error.what());
        return;
    }

    if (table.rowCount() == 0)
    {
        if (!result.isEmpty()) result += ". ";
        if (filter_by != 0) result += "Нет подходящих задач";
        else result += "Список задач пуст";
    }
    message.setText(result);
}

void TasksWindow::saveCompleted()
{
    try
    {
        if (buildCompletedFile(file_name, owner_id)) message.setText("Второй файл сформирован");
        else message.setText("Выполненных задач нет. Создан пустой файл");
    }
    catch (const exception& error)
    {
        QMessageBox::warning(this, "Ошибка", error.what());
    }
}

void TasksWindow::showCompleted()
{
    try
    {
        ifstream input(COMPLETED_FILE, ios::binary);
        if (!input && !filesystem::exists(COMPLETED_FILE))
        {
            QMessageBox::warning(this, "Второй файл", "Файл не найден");
            return;
        }
        checkFile(input);

        QDialog window(this);
        window.setWindowTitle("Выполненные задачи");
        window.resize(720, 340);
        QTableWidget completed_table;
        prepareTable(completed_table);
        Task task;
        while (readTask(input, task))
        {
            if (task.owner_id == owner_id) addTaskRow(completed_table, task);
        }
        input.close();
        QLabel result("Список задач пуст");
        QPushButton close("Закрыть");
        QVBoxLayout layout(&window);
        layout.addWidget(&completed_table);
        if (completed_table.rowCount() == 0) layout.addWidget(&result);
        layout.addWidget(&close);
        connect(&close, &QPushButton::clicked, &window, &QDialog::accept);
        window.exec();
    }
    catch (const exception& error)
    {
        QMessageBox::warning(this, "Ошибка", error.what());
    }
}

void TasksWindow::showStatistics()
{
    try
    {
        int total, done_count;
        countTasks(file_name, owner_id, total, done_count);

        QString result = "Всего задач: " + QString::number(total);
        result += "\nВыполнено: " + QString::number(done_count);
        result += "\nНе выполнено: " + QString::number(total - done_count);
        if (total == 0) result += "\nНет данных для расчёта процента";
        else result += "\nПроцент выполнения: " + QString::number(done_count * 100.0 / total) + " %";

        QMessageBox window(QMessageBox::Information, "Статистика", result, QMessageBox::NoButton, this);
        window.addButton("Закрыть", QMessageBox::AcceptRole);
        window.exec();
    }
    catch (const exception& error)
    {
        QMessageBox::warning(this, "Ошибка", error.what());
    }
}

bool TasksWindow::selectedTask(Task& task)
{
    QTableWidgetItem* selected = table.item(table.currentRow(), 0);
    if (selected == nullptr || !selected -> isSelected())
    {
        message.setText("Выберите задачу");
        return false;
    }

    int task_id = selected -> text().toInt();
    ifstream input(file_name, ios::binary);
    checkFile(input);
    if (!findTask(input, task_id, owner_id, task))
    {
        refreshTable("Задача не найдена");
        return false;
    }
    return true;
}

void TasksWindow::addTask()
{
    try
    {
        Task task = {};
        TaskForm form(this, task);
        if (form.exec() != QDialog::Accepted)
        {
            message.setText("Операция отменена");
            return;
        }
        saveNewTask(file_name, owner_id, task);
        refreshTable("Задача добавлена");
    }
    catch (const exception& error)
    {
        QMessageBox::warning(this, "Ошибка", error.what());
    }
}

void TasksWindow::editTask()
{
    try
    {
        Task task = {};
        if (!selectedTask(task)) return;
        TaskForm form(this, task);
        if (form.exec() != QDialog::Accepted)
        {
            message.setText("Операция отменена");
            return;
        }
        saveChanges(file_name, owner_id, task, false);
        refreshTable("Задача изменена");
    }
    catch (const exception& error)
    {
        QMessageBox::warning(this, "Ошибка", error.what());
    }
}

void TasksWindow::deleteTask()
{
    try
    {
        Task task = {};
        if (!selectedTask(task)) return;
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
    }
    catch (const exception& error)
    {
        QMessageBox::warning(this, "Ошибка", error.what());
    }
}

void TasksWindow::changeStatus()
{
    try
    {
        Task task = {};
        if (!selectedTask(task)) return;
        task.done = !task.done;
        saveChanges(file_name, owner_id, task, false);
        refreshTable("Статус изменён");
    }
    catch (const exception& error)
    {
        QMessageBox::warning(this, "Ошибка", error.what());
    }
}

LoginForm::LoginForm(QWidget* parent, bool register_user) : QDialog(parent), registration(register_user)
{
    setWindowTitle("Kultask");
    password.setEchoMode(QLineEdit::Password);
    QPushButton* submit = new QPushButton("Войти");
    QPushButton* second = new QPushButton("Регистрация");
    if (registration)
    {
        setWindowTitle("Регистрация");
        submit -> setText("Зарегистрироваться");
        second -> setText("Отмена");
    }

    setFixedWidth(380);
    login.setPlaceholderText("Введите логин");
    password.setPlaceholderText("Введите пароль");
    QLabel* title = new QLabel("Kultask");
    QLabel* subtitle = new QLabel("Вход в учётную запись");
    if (registration) subtitle -> setText("Создание учётной записи");

    QVBoxLayout* form = new QVBoxLayout(this);
    form -> setContentsMargins(30, 28, 30, 28);
    form -> setSpacing(10);
    form -> addWidget(title);
    form -> addWidget(subtitle);
    form -> addSpacing(14);
    form -> addWidget(new QLabel("Логин"));
    form -> addWidget(&login);
    form -> addWidget(new QLabel("Пароль"));
    form -> addWidget(&password);
    form -> addSpacing(10);
    form -> addWidget(submit);
    form -> addWidget(second);
    submit -> setDefault(true);

    connect(submit, &QPushButton::clicked, this, &LoginForm::submitForm);
    if (registration) connect(second, &QPushButton::clicked, this, &QDialog::reject);
    else connect(second, &QPushButton::clicked, this, &LoginForm::openRegistration);
}

void LoginForm::submitForm()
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
        QMessageBox::warning(this, "Ошибка", error.what());
    }
}

void LoginForm::openRegistration()
{
    LoginForm form(this, true);
    form.exec();
}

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
