#include "gui.h"
#include "auth.h"
#include "calendar.h"
#include "reports.h"
#include <QDataStream>
#include <QDir>
#include <QFile>
#include <QFormLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QItemSelectionModel>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include <exception>
#include <stdexcept>
#include <vector>

using namespace std;

const QStringList priorities = {"Низкий", "Средний", "Высокий"};
const QStringList statuses = {"Не выполнена", "Выполнена"};
const QStringList repeats = {"Без повторения", "Каждый день", "Каждую неделю", "Каждый месяц", "Каждый год"};

static void setupTable(QTableWidget &table)
{
    table.setColumnCount(9);
    table.setHorizontalHeaderLabels({"ID", "Название", "Категория", "Приоритет", "Срок", "Состояние", "Повторение", "Теги", "Описание"});
    table.setSelectionBehavior(QAbstractItemView::SelectRows);
    table.setEditTriggers(QAbstractItemView::NoEditTriggers);
    table.horizontalHeader()->setStretchLastSection(true);
    table.setColumnWidth(0, 55);
    table.setColumnWidth(1, 150);
    table.setColumnWidth(4, 125);
    table.setColumnWidth(6, 125);
}

static void addTaskRow(QTableWidget &table, const Task &task)
{
    QStringList tags;
    for (const string &tag : task.tags)
    {
        tags.append(QString::fromStdString(tag));
    }

    QStringList cells;
    cells << QString::number(task.id) << QString::fromStdString(task.title) << QString::fromStdString(task.category);
    cells << priorities[task.priority - 1] << srokZadachi(task).toString("dd.MM.yyyy HH:mm") << statuses[task.done];
    cells << repeats[task.repeatType] << tags.join(", ") << QString::fromStdString(task.description);
    int row = table.rowCount();
    table.insertRow(row);
    for (int column = 0; column < table.columnCount(); column++)
    {
        table.setItem(row, column, new QTableWidgetItem(cells[column]));
    }
}

TaskForm::TaskForm(QWidget *parent, Task &currentTask, const QStringList &categories)
    : QDialog(parent), task(currentTask)
{
    setWindowTitle(task.id == 0 ? "Добавить задачу" : "Изменить задачу");
    title.setText(QString::fromStdString(task.title));
    description.setPlainText(QString::fromStdString(task.description));
    description.setFixedHeight(90);

    category.setEditable(true);
    category.setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    category.setMinimumContentsLength(22);
    category.addItems(categories);
    category.setCurrentText(QString::fromStdString(task.category));
    priority.addItems(priorities);
    priority.setCurrentIndex(task.priority - 1);
    status.addItems(statuses);
    status.setCurrentIndex(task.done);
    repeat.addItems(repeats);
    repeat.setCurrentIndex(task.repeatType);

    date.setCalendarPopup(true);
    date.setDisplayFormat("dd.MM.yyyy");
    date.setDateRange(QDate(1, 1, 1), QDate(9999, 12, 31));
    date.setDate(task.id == 0 ? QDate::currentDate() : taskDate(task));
    time.setDisplayFormat("HH:mm");
    time.setTime(task.id == 0 ? QTime(23, 59) : QTime(task.hour, task.minute));

    QStringList tagList;
    for (const string &tag : task.tags)
    {
        tagList.append(QString::fromStdString(tag));
    }
    tags.setText(tagList.join(", "));
    tags.setPlaceholderText("Через запятую");

    QPushButton *save = new QPushButton("Сохранить");
    QPushButton *cancel = new QPushButton("Отмена");
    QFormLayout *form = new QFormLayout(this);
    form->addRow("Название", &title);
    form->addRow("Описание", &description);
    form->addRow("Категория", &category);
    form->addRow("Приоритет", &priority);
    form->addRow("Дата выполнения", &date);
    form->addRow("Время выполнения", &time);
    form->addRow("Состояние", &status);
    form->addRow("Повторение", &repeat);
    form->addRow("Теги", &tags);
    form->addRow(save, cancel);
    save->setDefault(true);

    connect(save, &QPushButton::clicked, this, &TaskForm::saveTask);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
}

void TaskForm::saveTask()
{
    try
    {
        Task updated = task;
        updated.title = title.text().trimmed().toStdString();
        updated.description = description.toPlainText().toStdString();
        updated.category = category.currentText().trimmed().toStdString();
        updated.priority = priority.currentIndex() + 1;
        updated.day = date.date().day();
        updated.month = date.date().month();
        updated.year = date.date().year();
        updated.hour = time.time().hour();
        updated.minute = time.time().minute();
        updated.repeatType = repeat.currentIndex();
        updated.tags.clear();

        QStringList tagList;
        for (const QString &part : tags.text().split(','))
        {
            const QString tag = part.trimmed();
            if (!tag.isEmpty() && !tagList.contains(tag, Qt::CaseInsensitive))
            {
                tagList.append(tag);
                updated.tags.push_back(tag.toStdString());
            }
        }

        proveritZadachu(updated);
        setTaskDone(updated, status.currentIndex() == 1);
        task = updated;
        accept();
    }
    catch (const exception &error)
    {
        QMessageBox::warning(this, "Ошибка", QString::fromUtf8(error.what()));
    }
}

TasksWindow::TasksWindow(const QString &dataDir, const QString &login, int userId)
    : ownerId(userId), loginName(login)
{
    QDir dir(dataDir);
    fileName = dir.filePath("tasks.dat");
    completedFile = dir.filePath("completed.dat");
    usersFile = dir.filePath("users.dat");
    setWindowTitle("Kultask — Мои задачи");
    resize(1000, 620);
    message.setTextFormat(Qt::PlainText);
    message.setWordWrap(true);
    calendarMessage.setTextFormat(Qt::PlainText);
    completedMessage.setTextFormat(Qt::PlainText);
    statistics.setTextFormat(Qt::PlainText);
    statistics.setAlignment(Qt::AlignTop | Qt::AlignLeft);
    accountLogin.setTextFormat(Qt::PlainText);
    accountLogin.setWordWrap(true);
    statistics.setTextInteractionFlags(Qt::TextSelectableByMouse);

    setupTable(table);
    table.setSelectionMode(QAbstractItemView::ExtendedSelection);
    setupTable(calendarTable);
    setupTable(completedTable);
    addTasksTab();
    addCalendarTab();
    addCompletedTab();
    addStatisticsTab();
    addAccountTab();

    QPushButton *logout = new QPushButton("Выйти из учётной записи");
    QPushButton *exit = new QPushButton("Завершить работу");
    QHBoxLayout *buttons = new QHBoxLayout;
    buttons->addStretch();
    buttons->addWidget(logout);
    buttons->addWidget(exit);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(&tabs);
    layout->addLayout(buttons);

    connect(logout, &QPushButton::clicked, this, &QDialog::accept);
    connect(exit, &QPushButton::clicked, this, &QDialog::reject);
    connect(&tabs, &QTabWidget::currentChanged, this, &TasksWindow::changeTab);
    obnovitTablicu("");
}

void TasksWindow::addTasksTab()
{
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);

    searchField.addItems({"По ID", "По названию"});
    searchInput.setPlaceholderText("ID или часть названия");
    QPushButton *apply = new QPushButton("Применить");
    QPushButton *reset = new QPushButton("Сбросить");
    QHBoxLayout *search = new QHBoxLayout;
    search->addWidget(new QLabel("Поиск"));
    search->addWidget(&searchField);
    search->addWidget(&searchInput, 1);
    search->addWidget(apply);
    search->addWidget(reset);
    layout->addLayout(search);

    filterField.addItems({"Все задачи", "Категория", "Тег", "Приоритет", "Состояние", "На сегодня", "Предстоящие", "Просроченные"});
    filterValue.setEnabled(false);
    sortField.addItems({"По порядку в файле", "По приоритету", "По сроку"});
    sortDirection.addItems({"По возрастанию", "По убыванию"});
    QHBoxLayout *view = new QHBoxLayout;
    view->addWidget(new QLabel("Фильтр"));
    view->addWidget(&filterField);
    view->addWidget(&filterValue, 1);
    view->addWidget(new QLabel("Сортировка"));
    view->addWidget(&sortField);
    view->addWidget(&sortDirection);
    layout->addLayout(view);
    layout->addWidget(&table, 1);
    layout->addWidget(&message);

    // Кнопки идут в том же порядке, что и действия в Action.
    QStringList names = {"Добавить", "Изменить", "Копировать", "Изменить статус", "Выполнить выбранные", "Удалить выбранные"};
    QHBoxLayout *buttons = new QHBoxLayout;
    QHBoxLayout *moreButtons = new QHBoxLayout;
    int action = 0;
    for (const QString &name : names)
    {
        QPushButton *button = new QPushButton(name);
        if (action < CompleteSelected)
        {
            buttons->addWidget(button);
        }
        else
        {
            moreButtons->addWidget(button);
        }
        actions.addButton(button, action);
        action++;
    }
    QPushButton *rename = new QPushButton("Переименовать категорию");
    moreButtons->addWidget(rename);
    layout->addLayout(buttons);
    layout->addLayout(moreButtons);

    connect(&actions, &QButtonGroup::idClicked, this, &TasksWindow::changeTask);
    connect(rename, &QPushButton::clicked, this, &TasksWindow::renameTaskCategory);
    connect(apply, &QPushButton::clicked, this, [this] { obnovitTablicu(""); });
    connect(&searchInput, &QLineEdit::returnPressed, this, [this] { obnovitTablicu(""); });
    connect(&filterField, &QComboBox::currentIndexChanged, this, &TasksWindow::chooseFilter);
    connect(reset, &QPushButton::clicked, this, &TasksWindow::resetView);
    tabs.addTab(page, "Задачи");
}

void TasksWindow::addCalendarTab()
{
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);
    calendar.setMinimumDate(QDate(1, 1, 1));
    calendar.setMaximumDate(QDate(9999, 12, 31));
    layout->addWidget(&calendar);
    layout->addWidget(&calendarTable, 1);
    layout->addWidget(&calendarMessage);
    connect(&calendar, &QCalendarWidget::selectionChanged, this, &TasksWindow::showCalendar);
    tabs.addTab(page, "Календарь");
}

void TasksWindow::addCompletedTab()
{
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);
    QPushButton *save = new QPushButton("Сформировать второй файл");
    QPushButton *open = new QPushButton("Просмотреть второй файл");
    QHBoxLayout *buttons = new QHBoxLayout;
    buttons->addWidget(save);
    buttons->addWidget(open);
    buttons->addStretch();
    layout->addLayout(buttons);
    layout->addWidget(&completedTable, 1);
    layout->addWidget(&completedMessage);
    connect(save, &QPushButton::clicked, this, &TasksWindow::saveCompleted);
    connect(open, &QPushButton::clicked, this, [this] { showCompleted(""); });
    tabs.addTab(page, "Выполненные");
}

void TasksWindow::addStatisticsTab()
{
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);
    QScrollArea *area = new QScrollArea;
    area->setWidget(&statistics);
    area->setWidgetResizable(true);
    layout->addWidget(area);
    tabs.addTab(page, "Статистика");
}

void TasksWindow::addAccountTab()
{
    QWidget *page = new QWidget;
    QPushButton *login = new QPushButton("Сменить логин");
    QPushButton *password = new QPushButton("Сменить пароль");
    QVBoxLayout *layout = new QVBoxLayout(page);
    accountLogin.setText("Логин: " + loginName);
    layout->addWidget(&accountLogin);
    layout->addWidget(login, 0, Qt::AlignLeft);
    layout->addWidget(password, 0, Qt::AlignLeft);
    layout->addStretch();
    connect(login, &QPushButton::clicked, this, &TasksWindow::editLogin);
    connect(password, &QPushButton::clicked, this, &TasksWindow::editPassword);
    tabs.addTab(page, "Учётная запись");
}

void TasksWindow::chooseFilter(int field)
{
    filterValue.clear();
    filterValue.setEditable(field == ByCategory || field == ByTag);
    filterValue.setEnabled(field >= ByCategory && field <= ByStatus);
    if (field == ByPriority)
    {
        filterValue.addItems(priorities);
    }
    else if (field == ByStatus)
    {
        filterValue.addItems(statuses);
    }
    else if (field == ByCategory)
    {
        filterValue.lineEdit()->setPlaceholderText("Название категории");
    }
    else if (field == ByTag)
    {
        filterValue.lineEdit()->setPlaceholderText("Тег");
    }
}

void TasksWindow::changeTab(int tab)
{
    if (tab == CalendarTab)
    {
        showCalendar();
    }
    else if (tab == StatisticsTab)
    {
        pokazatStatistiku();
    }
}

void TasksWindow::resetView()
{
    searchInput.clear();
    filterField.setCurrentIndex(AllTasks);
    sortField.setCurrentIndex(0);
    sortDirection.setCurrentIndex(0);
    obnovitTablicu("");
}

void TasksWindow::obnovitTablicu(QString result)
{
    table.setRowCount(0);
    try
    {
        const QString query = searchInput.text().trimmed();
        const QString filterText = filterValue.currentText().trimmed();
        const int filter = filterField.currentIndex();
        const int value = filterValue.currentIndex();
        const int sortBy = sortField.currentIndex();
        const QDateTime now = QDateTime::currentDateTime();
        Task task;

        if (!query.isEmpty() && searchField.currentIndex() == 0)
        {
            bool isNumber = false;
            int taskId = query.toInt(&isNumber);
            if (!isNumber || taskId <= 0)
            {
                throw runtime_error("Введите положительный ID задачи");
            }
            bool found = findTask(fileName, taskId, ownerId, task);
            if (found && proverkaFiltra(task, filter, filterText, value, now))
            {
                addTaskRow(table, task);
            }
        }
        else
        {
            QFile file(fileName);
            openTaskFile(file);
            QDataStream input(&file);
            input.setVersion(QDataStream::Qt_6_0);
            vector<Task> sortedTasks;
            while (readTask(input, task))
            {
                if (task.ownerId != ownerId)
                {
                    continue;
                }
                if (!query.isEmpty() && !podhoditNazvanie(task, query))
                {
                    continue;
                }
                if (!proverkaFiltra(task, filter, filterText, value, now))
                {
                    continue;
                }
                if (sortBy == 0)
                {
                    addTaskRow(table, task);
                }
                else
                {
                    // Запоминаем только подходящие записи для сортировки вывода.
                    sortedTasks.push_back(task);
                }
            }
            if (sortBy != 0)
            {
                sortTasks(sortedTasks, sortBy, sortDirection.currentIndex() == 0);
                for (const Task &sortedTask : sortedTasks)
                {
                    addTaskRow(table, sortedTask);
                }
            }
        }

        if (table.rowCount() == 0)
        {
            if (!result.isEmpty())
            {
                result += ". ";
            }
            if (!query.isEmpty())
            {
                result += "Задача не найдена";
            }
            else
            {
                result += filter == AllTasks ? "Список задач пуст" : "Нет подходящих задач";
            }
        }
    }
    catch (const exception &error)
    {
        table.setRowCount(0);
        if (!result.isEmpty())
        {
            result += ". ";
        }
        result += QString::fromUtf8(error.what());
    }
    message.setText(result);
}

void TasksWindow::changeTask(int action)
{
    try
    {
        vector<int> ids;
        if (action != Add)
        {
            for (const QModelIndex &row : table.selectionModel()->selectedRows(0))
            {
                ids.push_back(table.item(row.row(), 0)->text().toInt());
            }
            if (ids.empty())
            {
                message.setText("Выберите задачу");
                return;
            }
        }

        if (action == Remove)
        {
            QMessageBox confirm(QMessageBox::Question, "Удаление", "Удалить выбранные задачи?", QMessageBox::NoButton, this);
            QPushButton *yes = confirm.addButton("Да", QMessageBox::YesRole);
            QPushButton *no = confirm.addButton("Нет", QMessageBox::NoRole);
            confirm.setDefaultButton(no);
            confirm.exec();
            if (confirm.clickedButton() != yes)
            {
                message.setText("Операция отменена");
                return;
            }
            changeTasks(fileName, ownerId, ids, true);
            obnovitTablicu(ids.size() == 1 ? "Задача удалена" : "Задачи удалены");
            return;
        }
        if (action == CompleteSelected)
        {
            changeTasks(fileName, ownerId, ids, false);
            obnovitTablicu("Выбранные задачи обработаны");
            return;
        }

        Task task;
        if (action != Add)
        {
            if (ids.size() != 1)
            {
                message.setText("Выберите одну задачу");
                return;
            }
            if (!findTask(fileName, ids.front(), ownerId, task))
            {
                obnovitTablicu("");
                message.setText("Задача не найдена");
                return;
            }
        }

        if (action == Add || action == Edit)
        {
            TaskForm form(this, task, getCategories(fileName, ownerId));
            if (form.exec() != QDialog::Accepted)
            {
                message.setText("Операция отменена");
                return;
            }
        }

        if (action == Add || action == Copy)
        {
            saveNewTask(fileName, ownerId, task);
            obnovitTablicu(action == Add ? "Задача добавлена" : "Создана копия задачи");
            return;
        }
        if (action == ChangeStatus)
        {
            setTaskDone(task, !task.done);
        }
        saveChanges(fileName, ownerId, task);
        obnovitTablicu(action == Edit ? "Задача изменена" : "Состояние задачи обновлено");
    }
    catch (const exception &error)
    {
        QMessageBox::warning(this, "Ошибка", QString::fromUtf8(error.what()));
    }
}

void TasksWindow::renameTaskCategory()
{
    try
    {
        const QStringList categories = getCategories(fileName, ownerId);
        if (categories.isEmpty())
        {
            message.setText("Категорий пока нет");
            return;
        }

        QDialog dialog(this);
        dialog.setWindowTitle("Переименовать категорию");
        QComboBox oldName;
        oldName.setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        oldName.setMinimumContentsLength(22);
        oldName.addItems(categories);
        QLineEdit newName;
        QPushButton *save = new QPushButton("Сохранить");
        QPushButton *cancel = new QPushButton("Отмена");
        QFormLayout *form = new QFormLayout(&dialog);
        form->addRow("Категория", &oldName);
        form->addRow("Новое название", &newName);
        form->addRow(save, cancel);
        save->setDefault(true);
        connect(cancel, &QPushButton::clicked, &dialog, &QDialog::reject);
        connect(save, &QPushButton::clicked, &dialog, &QDialog::accept);
        while (dialog.exec() == QDialog::Accepted)
        {
            try
            {
                string from = oldName.currentText().toStdString();
                string to = newName.text().trimmed().toStdString();
                renameCategory(fileName, ownerId, from, to);
                obnovitTablicu("Категория переименована");
                return;
            }
            catch (const exception &error)
            {
                QMessageBox::warning(this, "Ошибка", QString::fromUtf8(error.what()));
            }
        }
    }
    catch (const exception &error)
    {
        QMessageBox::warning(this, "Ошибка", QString::fromUtf8(error.what()));
    }
}

void TasksWindow::showFileTasks(bool calendarView, const QString &result)
{
    QTableWidget &view = calendarView ? calendarTable : completedTable;
    QLabel &viewMessage = calendarView ? calendarMessage : completedMessage;
    QString path = calendarView ? fileName : completedFile;
    QDate date = calendar.selectedDate();
    view.setRowCount(0);
    try
    {
        QFile file(path);
        openTaskFile(file);
        QDataStream input(&file);
        input.setVersion(QDataStream::Qt_6_0);
        Task task;
        while (readTask(input, task))
        {
            if (task.ownerId != ownerId)
            {
                continue;
            }
            bool show = task.done;
            if (calendarView)
            {
                show = taskDate(task) == date;
            }
            if (show)
            {
                addTaskRow(view, task);
            }
        }

        if (!result.isEmpty())
        {
            viewMessage.setText(result);
        }
        else if (view.rowCount() == 0)
        {
            viewMessage.setText(calendarView ? "На эту дату задач нет" : "Выполненных задач нет");
        }
        else
        {
            viewMessage.clear();
        }
    }
    catch (const exception &error)
    {
        view.setRowCount(0);
        viewMessage.setText(QString::fromUtf8(error.what()));
    }
}

void TasksWindow::showCalendar()
{
    showFileTasks(true);
}

void TasksWindow::showCompleted(const QString &result)
{
    showFileTasks(false, result);
}

void TasksWindow::saveCompleted()
{
    try
    {
        bool found = sozdatOtchet(fileName, completedFile, ownerId);
        if (found)
        {
            showCompleted("Второй файл сформирован");
        }
        else
        {
            showCompleted("Выполненных задач нет. Создан пустой файл");
        }
    }
    catch (const exception &error)
    {
        QMessageBox::warning(this, "Ошибка", QString::fromUtf8(error.what()));
    }
}

void TasksWindow::pokazatStatistiku()
{
    try
    {
        TaskStatistics stats = poschitatZadachi(fileName, ownerId);
        QString text = "Всего задач: " + QString::number(stats.total) + "\n";
        text += "Выполнено: " + QString::number(stats.done) + "\n";
        text += "Не выполнено: " + QString::number(stats.total - stats.done) + "\n";
        if (stats.total == 0)
        {
            text += "Нет данных для расчёта процента\n";
        }
        else
        {
            double percent = 100.0 * stats.done / stats.total;
            text += "Процент выполнения: " + QString::number(percent, 'f', 1) + " %\n";
        }
        text += "\nНа сегодня: " + QString::number(stats.today) + "\n";
        text += "Предстоящие: " + QString::number(stats.upcoming) + "\n";
        text += "Просроченные: " + QString::number(stats.overdue) + "\n\nПо приоритетам\n";
        for (int i = 0; i < 3; i++)
        {
            text += priorities[i] + " — " + QString::number(stats.priorities[i]) + '\n';
        }
        if (!stats.categories.empty())
        {
            text += "\nПо категориям\n";
            for (const pair<const string, int> &entry : stats.categories)
            {
                QString name = QString::fromStdString(entry.first);
                text += name + " — " + QString::number(entry.second) + '\n';
            }
        }
        statistics.setText(text);
    }
    catch (const exception &error)
    {
        statistics.setText(QString::fromUtf8(error.what()));
    }
}

void TasksWindow::editLogin()
{
    QInputDialog dialog(this);
    dialog.setWindowTitle("Смена логина");
    dialog.setLabelText("Новый логин");
    dialog.setTextValue(loginName);
    dialog.setOkButtonText("Сохранить");
    dialog.setCancelButtonText("Отмена");
    while (dialog.exec() == QDialog::Accepted)
    {
        try
        {
            const QString newLogin = dialog.textValue().trimmed();
            changeLogin(usersFile, ownerId, newLogin.toStdString());
            loginName = newLogin;
            accountLogin.setText("Логин: " + loginName);
            QMessageBox::information(this, "Учётная запись", "Логин изменён");
            return;
        }
        catch (const exception &error)
        {
            QMessageBox::warning(this, "Ошибка", QString::fromUtf8(error.what()));
        }
    }
}

void TasksWindow::editPassword()
{
    QDialog dialog(this);
    dialog.setWindowTitle("Смена пароля");
    QLineEdit password, newPassword;
    password.setEchoMode(QLineEdit::Password);
    newPassword.setEchoMode(QLineEdit::Password);
    QPushButton *save = new QPushButton("Сохранить");
    QPushButton *cancel = new QPushButton("Отмена");
    QFormLayout *form = new QFormLayout(&dialog);
    form->addRow("Текущий пароль", &password);
    form->addRow("Новый пароль", &newPassword);
    form->addRow(save, cancel);
    save->setDefault(true);

    connect(cancel, &QPushButton::clicked, &dialog, &QDialog::reject);
    connect(save, &QPushButton::clicked, &dialog, &QDialog::accept);
    while (dialog.exec() == QDialog::Accepted)
    {
        try
        {
            string current = password.text().toStdString();
            string next = newPassword.text().toStdString();
            changePassword(usersFile, ownerId, current, next);
            QMessageBox::information(this, "Учётная запись", "Пароль изменён");
            return;
        }
        catch (const exception &error)
        {
            QMessageBox::warning(this, "Ошибка", QString::fromUtf8(error.what()));
        }
    }
}

LoginForm::LoginForm(QWidget *parent, bool isRegistration, const QString &fileName)
    : QDialog(parent), usersFile(fileName), registration(isRegistration)
{
    setWindowTitle(registration ? "Регистрация" : "Kultask");
    password.setEchoMode(QLineEdit::Password);
    QPushButton *submit = new QPushButton(registration ? "Зарегистрироваться" : "Войти");
    QPushButton *second = new QPushButton(registration ? "Отмена" : "Регистрация");
    QFormLayout *form = new QFormLayout(this);
    form->addRow("Логин", &login);
    form->addRow("Пароль", &password);
    form->addRow(submit, second);
    submit->setDefault(true);

    connect(submit, &QPushButton::clicked, this, &LoginForm::submitForm);
    if (registration)
    {
        connect(second, &QPushButton::clicked, this, &QDialog::reject);
    }
    else
    {
        connect(second, &QPushButton::clicked, this, &LoginForm::openRegistration);
    }
}

void LoginForm::submitForm()
{
    try
    {
        loginName = login.text().trimmed();
        const string loginText = loginName.toStdString();
        const string passwordText = password.text().toStdString();
        if (registration)
        {
            registerUser(usersFile, loginText, passwordText);
            QMessageBox::information(this, "Регистрация", "Учётная запись создана");
        }
        else
        {
            ownerId = loginUser(usersFile, loginText, passwordText);
            if (ownerId == 0)
            {
                QMessageBox::warning(this, "Вход", "Неверный логин или пароль");
                password.clear();
                password.setFocus();
                return;
            }
        }
        password.clear();
        accept();
    }
    catch (const exception &error)
    {
        QMessageBox::warning(this, "Ошибка", QString::fromUtf8(error.what()));
    }
}

void LoginForm::openRegistration()
{
    LoginForm form(this, true, usersFile);
    if (form.exec() == QDialog::Accepted)
    {
        login.setText(form.loginName);
        password.clear();
        password.setFocus();
    }
}

void showLogin(const QString &dataDir)
{
    while (true)
    {
        LoginForm login(nullptr, false, QDir(dataDir).filePath("users.dat"));
        if (login.exec() != QDialog::Accepted || login.ownerId <= 0)
        {
            return;
        }

        TasksWindow tasks(dataDir, login.loginName, login.ownerId);
        if (tasks.exec() != QDialog::Accepted)
        {
            return;
        }
    }
}
