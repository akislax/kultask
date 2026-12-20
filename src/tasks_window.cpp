#include "tasks_window.h"
#include "users.h"
#include "dates.h"
#include "reports.h"
#include "tasks.h"
#include "task_form.h"
#include "theme.h"
#include <QBrush>
#include <QDateTime>
#include <QTimeZone>
#include <QFormLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QItemSelectionModel>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QTextCharFormat>
#include <QVBoxLayout>
#include <QTimer>
#include <exception>
#include <stdexcept>
#include <vector>

using namespace std;

static void setupTable(QTableWidget &table)
{
    table.setColumnCount(8);
    table.setHorizontalHeaderLabels({"Название", "Категория", "Приоритет", "Срок", "Состояние", "Повторение", "Теги", "Описание"});
    table.setSelectionBehavior(QAbstractItemView::SelectRows);
    table.setEditTriggers(QAbstractItemView::NoEditTriggers);
    table.setAlternatingRowColors(true);
    table.setWordWrap(true);
    table.verticalHeader()->setMinimumSectionSize(34);
    table.verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table.horizontalHeader()->setStretchLastSection(true);
    table.setColumnWidth(0, 170);
    table.setColumnWidth(1, 115);
    table.setColumnWidth(2, 105);
    table.setColumnWidth(3, 145);
    table.setColumnWidth(4, 145);
    table.setColumnWidth(5, 145);
    table.setColumnWidth(6, 160);
    table.setColumnWidth(7, 150);
    table.verticalHeader()->show();
}

static void addTaskRow(QTableWidget &table, const Task &task)
{
    QStringList tags;
    for (const string &tag : task.tags)
    {
        tags.append(QString::fromStdString(tag));
    }

    const int priorityIndex = task.priority - 1;
    const QStringList cells = {
        QString::fromStdString(task.title),
        QString::fromStdString(task.category),
        priorities[priorityIndex],
        QDate(task.year, task.month, task.day).toString("dd.MM.yyyy") + " " + QTime(task.hour, task.minute).toString("HH:mm"),
        statuses[task.done],
        repeats[task.repeat],
        tags.join(", "),
        QString::fromStdString(task.description)
    };
    int row = table.rowCount();
    table.insertRow(row);
    for (int column = 0; column < table.columnCount(); column++)
    {
        QTableWidgetItem *item = new QTableWidgetItem(cells[column]);
        item->setToolTip(cells[column]);
        if (column == 0)
        {
            item->setData(Qt::UserRole, task.id);
        }
        table.setItem(row, column, item);
    }

    const QColor priorityColors[] = {successTint, warningTint, dangerTint};
    table.item(row, 2)->setBackground(QBrush(priorityColors[priorityIndex]));
    if (task.done)
    {
        table.item(row, 4)->setBackground(QBrush(successTint));
    }
    else if (isOverdue(task, currentDateTime()))
    {
        table.item(row, 3)->setBackground(QBrush(dangerTint));
    }
}

TasksWindow::TasksWindow(ServerConnection *connection, const QString &login)
    : QDialog(nullptr, mainWindowFlags), server(connection), loginName(login)
{
    setWindowTitle("Kultask — " + loginName);
    resize(1080, 660);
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
    layout->setContentsMargins(18, 18, 18, 18);
    layout->setSpacing(12);
    layout->addWidget(&currentDateLabel, 0, Qt::AlignRight);
    layout->addWidget(&tabs);
    layout->addLayout(buttons);

    connect(logout, &QPushButton::clicked, this, &TasksWindow::logout);
    connect(exit, &QPushButton::clicked, this, &QDialog::reject);
    connect(&tabs, &QTabWidget::currentChanged, this, &TasksWindow::changeTab);
    QTimer::singleShot(0, this, [this] { showTasks(""); });
}

void TasksWindow::addTasksTab()
{
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setSpacing(10);

    searchInput.setPlaceholderText("Введите часть названия");
    QPushButton *apply = new QPushButton("Применить");
    QPushButton *reset = new QPushButton("Сбросить");
    QHBoxLayout *search = new QHBoxLayout;
    search->addWidget(new QLabel("Поиск"));
    search->addWidget(&searchInput, 1);
    search->addWidget(apply);
    search->addWidget(reset);
    layout->addLayout(search);

    filterField.addItems({"Все задачи", "Категория", "Тег", "Приоритет", "Состояние", "На сегодня", "Предстоящие", "Просроченные"});
    filterValue.setEnabled(false);
    sortField.addItems({"По порядку добавления", "По приоритету", "По сроку"});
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

    // кнопки идут в том же порядке, что и действия в Action
    QStringList names = {"Добавить", "Изменить", "Копировать", "Изменить статус", "Выполнить выбранные", "Удалить выбранные"};
    QHBoxLayout *buttons = new QHBoxLayout;
    QHBoxLayout *moreButtons = new QHBoxLayout;
    int action = 0;
    for (const QString &name : names)
    {
        QPushButton *button = new QPushButton(name);
        if (action == Add)
        {
            button->setProperty("buttonRole", "primary");
        }
        else if (action == Remove)
        {
            button->setProperty("buttonRole", "danger");
        }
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

    connect(&actions, &QButtonGroup::idClicked, this, &TasksWindow::handleTaskAction);
    // отключаем обработчик вместе с группой кнопок при закрытии окна
    connect(&table, &QTableWidget::itemSelectionChanged, &actions, [this] { updateTaskButtons(); });
    connect(rename, &QPushButton::clicked, this, &TasksWindow::renameTaskCategory);
    connect(apply, &QPushButton::clicked, this, [this] { showTasks(""); });
    connect(&searchInput, &QLineEdit::returnPressed, this, [this] { showTasks(""); });
    connect(&filterField, &QComboBox::currentIndexChanged, this, &TasksWindow::chooseFilter);
    connect(reset, &QPushButton::clicked, this, &TasksWindow::resetView);
    tabs.addTab(page, "Задачи");
}

void TasksWindow::addCalendarTab()
{
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);
    styleCalendar(calendar);
    calendar.setMinimumDate(QDate(1, 1, 1));
    calendar.setMaximumDate(QDate(9999, 12, 31));
    calendar.setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);

    QPushButton *today = new QPushButton("Сегодня");
    layout->addWidget(today, 0, Qt::AlignLeft);
    layout->addWidget(&calendar);

    QString colors = "<span style='background-color: %1'>&nbsp;&nbsp;&nbsp;</span> Предстоящие"
                     " &nbsp; <span style='background-color: %2'>&nbsp;&nbsp;&nbsp;</span> Просроченные"
                     " &nbsp; <span style='background-color: %3'>&nbsp;&nbsp;&nbsp;</span> Выполненные";
    layout->addWidget(new QLabel(colors.arg(upcomingTint.name(), dangerTint.name(), successTint.name())));
    nearestTask.setTextFormat(Qt::PlainText);
    nearestTask.setWordWrap(true);
    layout->addWidget(&nearestTask);
    layout->addWidget(&calendarCount);
    calendarList.setSelectionMode(QAbstractItemView::NoSelection);
    layout->addWidget(&calendarList, 1);
    layout->addWidget(&calendarMessage);
    connect(&calendar, &QCalendarWidget::selectionChanged, this, &TasksWindow::showCalendar);
    connect(today, &QPushButton::clicked, this, [this]
    {
        QDate date = QDate::currentDate();
        if (calendar.selectedDate() == date)
        {
            showCalendar();
        }
        else
        {
            calendar.setSelectedDate(date);
        }
        calendar.showSelectedDate();
    });
    tabs.addTab(page, "Календарь");
}

void TasksWindow::addCompletedTab()
{
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->addWidget(&completedTable, 1);
    layout->addWidget(&completedMessage);
    tabs.addTab(page, "Выполненные");
}

void TasksWindow::addStatisticsTab()
{
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);
    QScrollArea *area = new QScrollArea;
    area->setObjectName("statisticsArea");
    statistics.setMargin(18);
    statistics.setBackgroundRole(QPalette::Base);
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
    QPushButton *remove = new QPushButton("Удалить учётную запись");
    remove->setProperty("buttonRole", "danger");
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setSpacing(10);
    accountLogin.setObjectName("accountLogin");
    accountLogin.setText("Логин: " + loginName);
    layout->addWidget(&accountLogin);
    layout->addWidget(login, 0, Qt::AlignLeft);
    layout->addWidget(password, 0, Qt::AlignLeft);
    layout->addWidget(remove, 0, Qt::AlignLeft);
    layout->addStretch();
    connect(login, &QPushButton::clicked, this, &TasksWindow::editLogin);
    connect(password, &QPushButton::clicked, this, &TasksWindow::editPassword);
    connect(remove, &QPushButton::clicked, this, &TasksWindow::deleteAccount);
    tabs.addTab(page, "Учётная запись");
}

void TasksWindow::chooseFilter(int field)
{
    filterValue.clear();
    const bool usesText = field == ByCategory || field == ByTag;
    const bool usesList = field == ByPriority || field == ByStatus;
    filterValue.setEditable(usesText);
    filterValue.setEnabled(usesText || usesList);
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

bool TasksWindow::sessionEnded()
{
    if (server->hasSession())
    {
        return false;
    }
    allTasks.clear();
    QMessageBox::information(this, "Kultask", "Сессия истекла. Войдите в учётную запись снова");
    accept();
    return true;
}

void TasksWindow::logout()
{
    try
    {
        server->logout();
        accept();
    }
    catch (const exception &error)
    {
        if (!sessionEnded())
        {
            QMessageBox::warning(this, "Ошибка", QString::fromUtf8(error.what()));
        }
    }
}

void TasksWindow::changeTab(int tab)
{
    currentDateLabel.setText(QDate::currentDate().toString("dd.MM.yyyy"));
    if (tab == TasksTab)
    {
        showTasks("");
        return;
    }
    if (tab == AccountTab)
    {
        try
        {
            loginName = QString::fromStdString(server->currentLogin());
            accountLogin.setText("Логин: " + loginName);
            setWindowTitle("Kultask — " + loginName);
        }
        catch (const exception &error)
        {
            if (!sessionEnded())
            {
                accountLogin.setText("Не удалось обновить логин: " + QString::fromUtf8(error.what()));
            }
        }
        return;
    }
    try
    {
        allTasks = getTasks(server);
        taskLoadError.clear();
    }
    catch (const exception &error)
    {
        if (sessionEnded())
        {
            return;
        }
        allTasks.clear();
        taskLoadError = QString::fromUtf8(error.what());
        showCalendar();
        showCompleted();
        showStatistics();
        QMessageBox::warning(this, "Ошибка", QString::fromUtf8(error.what()));
        completedMessage.setText("Не удалось обновить задачи");
        statistics.setText("Не удалось обновить задачи");
        return;
    }
    if (tab == CalendarTab)
    {
        showCalendar();
    }
    else if (tab == CompletedTab)
    {
        showCompleted();
    }
    else if (tab == StatisticsTab)
    {
        showStatistics();
    }
}

void TasksWindow::resetView()
{
    searchInput.clear();
    filterField.setCurrentIndex(AllTasks);
    sortField.setCurrentIndex(0);
    sortDirection.setCurrentIndex(0);
    showTasks("");
}

void TasksWindow::showTasks(QString result)
{
    QString details;
    table.setRowCount(0);
    try
    {
        const QString query = searchInput.text().trimmed();
        const string filterText = filterValue.currentText().trimmed().toStdString();
        const int filter = filterField.currentIndex();
        const int value = filterValue.currentIndex();
        const int sortBy = sortField.currentIndex();
        const tm now = currentDateTime();
        allTasks = getTasks(server);
        taskLoadError.clear();
        vector<Task> tasks = allTasks;
        sortTasks(tasks, sortBy, sortDirection.currentIndex() == 0);
        for (const Task &task : tasks)
        {
            if (!QString::fromStdString(task.title).contains(query, Qt::CaseInsensitive))
            {
                continue;
            }
            if (filter == ByTag)
            {
                bool found = false;
                for (const string &tag : task.tags)
                {
                    if (QString::fromStdString(tag).trimmed().compare(QString::fromStdString(filterText), Qt::CaseInsensitive) == 0)
                    {
                        found = true;
                        break;
                    }
                }
                if (!found)
                {
                    continue;
                }
            }
            if (matchFilter(task, filter, filterText, value, now))
            {
                addTaskRow(table, task);
            }
        }

        if (table.rowCount() == 0)
        {
            if (allTasks.empty())
            {
                details = "Список задач пуст";
            }
            else if (!query.isEmpty())
            {
                details = "Задача не найдена";
            }
            else
            {
                details = "Нет подходящих задач";
            }
        }
    }
    catch (const exception &error)
    {
        allTasks.clear();
        taskLoadError = QString::fromUtf8(error.what());
        table.setRowCount(0);
        if (sessionEnded())
        {
            return;
        }
        details = QString::fromUtf8(error.what());
    }
    if (!result.isEmpty() && !details.isEmpty())
    {
        result += ". ";
    }
    message.setText(result + details);
    currentDateLabel.setText(QDate::currentDate().toString("dd.MM.yyyy"));
    updateTaskButtons();
}

void TasksWindow::updateTaskButtons()
{
    const int selectedCount = table.selectionModel()->selectedRows(0).size();
    const bool oneTask = selectedCount == 1;
    const bool hasSelection = selectedCount > 0;
    actions.button(Edit)->setEnabled(oneTask);
    actions.button(Copy)->setEnabled(oneTask);
    actions.button(ChangeStatus)->setEnabled(oneTask);
    actions.button(CompleteSelected)->setEnabled(hasSelection);
    actions.button(Remove)->setEnabled(hasSelection);
}

void TasksWindow::addTaskFromForm()
{
    try
    {
        Task task;
        TaskForm form(this, task, getCategories(allTasks));
        if (form.exec() != QDialog::Accepted)
        {
            message.setText("Операция отменена");
            return;
        }
        addTask(server, task);
        showTasks("Задача добавлена");
    }
    catch (const exception &error)
    {
        if (!sessionEnded())
        {
            QMessageBox::warning(this, "Ошибка", QString::fromUtf8(error.what()));
        }
    }
}

void TasksWindow::handleTaskAction(int action)
{
    if (action == Add)
    {
        addTaskFromForm();
        return;
    }

    try
    {
        vector<int> ids;
        for (const QModelIndex &row : table.selectionModel()->selectedRows(0))
        {
            ids.push_back(table.item(row.row(), 0)->data(Qt::UserRole).toInt());
        }
        if (ids.empty())
        {
            message.setText("Выберите задачу");
            return;
        }

        if (action == Remove)
        {
            QMessageBox confirm(QMessageBox::Question, "Удаление", "Удалить выбранные задачи?", QMessageBox::NoButton, this);
            QPushButton *yes = confirm.addButton("Да", QMessageBox::YesRole);
            yes->setProperty("buttonRole", "danger");
            QPushButton *no = confirm.addButton("Нет", QMessageBox::NoRole);
            confirm.setDefaultButton(no);
            confirm.exec();
            if (confirm.clickedButton() != yes)
            {
                message.setText("Операция отменена");
                return;
            }
            changeTasks(server, ids, true);
            if (ids.size() == 1)
            {
                showTasks("Задача удалена");
            }
            else
            {
                showTasks("Задачи удалены");
            }
            return;
        }
        if (action == CompleteSelected)
        {
            changeTasks(server, ids, false);
            showTasks("Выбранные задачи обработаны");
            return;
        }

        if (ids.size() != 1)
        {
            message.setText("Выберите одну задачу");
            return;
        }
        if (action == Copy)
        {
            copyTask(server, ids.front());
            showTasks("Создана копия задачи");
            return;
        }
        if (action == ChangeStatus)
        {
            changeTaskStatus(server, ids.front());
            showTasks("Состояние задачи обновлено");
            return;
        }
        Task task;
        if (!findTask(server, ids.front(), task))
        {
            showTasks("Задача не найдена");
            return;
        }

        if (action == Edit)
        {
            TaskForm form(this, task, getCategories(allTasks));
            if (form.exec() != QDialog::Accepted)
            {
                message.setText("Операция отменена");
                return;
            }
        }

        editTask(server, task);
        showTasks("Задача изменена");
    }
    catch (const out_of_range &error)
    {
        showTasks(QString::fromUtf8(error.what()));
    }
    catch (const exception &error)
    {
        if (!sessionEnded())
        {
            QMessageBox::warning(this, "Ошибка", QString::fromUtf8(error.what()));
        }
    }
}

void TasksWindow::renameTaskCategory()
{
    try
    {
        const vector<string> categories = getCategories(allTasks);
        if (categories.empty())
        {
            message.setText("Категорий пока нет");
            return;
        }

        QDialog dialog(this);
        dialog.setWindowTitle("Переименовать категорию");
        QComboBox oldName;
        oldName.setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        oldName.setMinimumContentsLength(22);
        for (const string &name : categories)
        {
            oldName.addItem(QString::fromStdString(name));
        }
        QLineEdit newName;
        QPushButton *save = new QPushButton("Сохранить");
        save->setProperty("buttonRole", "primary");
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
                string oldCategory = oldName.currentText().toStdString();
                string newCategory = newName.text().trimmed().toStdString();
                renameCategory(server, oldCategory, newCategory);
                showTasks("Категория переименована");
                return;
            }
            catch (const out_of_range &error)
            {
                showTasks(QString::fromUtf8(error.what()));
                return;
            }
            catch (const exception &error)
            {
                if (sessionEnded())
                {
                    return;
                }
                QMessageBox::warning(this, "Ошибка", QString::fromUtf8(error.what()));
            }
        }
    }
    catch (const exception &error)
    {
        if (!sessionEnded())
        {
            QMessageBox::warning(this, "Ошибка", QString::fromUtf8(error.what()));
        }
    }
}

void TasksWindow::showCalendar()
{
    const QDate date = calendar.selectedDate();
    QDateTime nearestDeadline;
    QString nearestTitle;
    calendar.setDateTextFormat(QDate(), QTextCharFormat());
    calendarList.clear();
    calendarMessage.clear();
    currentDateLabel.setText(QDate::currentDate().toString("dd.MM.yyyy"));
    if (!taskLoadError.isEmpty())
    {
        calendarCount.setText(date.toString("dd.MM.yyyy"));
        nearestTask.clear();
        calendarMessage.setText("Не удалось обновить задачи: " + taskLoadError);
        return;
    }

    try
    {
        const tm now = currentDateTime();
        for (const Task &task : allTasks)
        {
            QDate day(task.year, task.month, task.day);
            bool overdue = isOverdue(task, now);
            QColor color = upcomingTint;
            if (task.done)
            {
                color = successTint;
            }
            else if (overdue)
            {
                color = dangerTint;
            }

            if (day == date)
            {
                QTime time(task.hour, task.minute);
                QString text = time.toString("HH:mm") + " — " + QString::fromStdString(task.title);
                QListWidgetItem *item = new QListWidgetItem(text, &calendarList);
                item->setBackground(color);
                item->setToolTip(text);
            }

            QTextCharFormat format = calendar.dateTextFormat(day);
            QColor previousColor = format.background().color();
            bool hasColor = format.hasProperty(QTextFormat::BackgroundBrush);
            bool canReplace = !hasColor || previousColor == successTint || overdue;
            if (canReplace && color != previousColor)
            {
                format.setBackground(color);
                calendar.setDateTextFormat(day, format);
            }

            if (task.done || overdue)
            {
                continue;
            }
            QDateTime deadline(day, QTime(task.hour, task.minute), QTimeZone::utc());
            if (!nearestDeadline.isValid() || deadline < nearestDeadline)
            {
                nearestDeadline = deadline;
                nearestTitle = QString::fromStdString(task.title);
            }
        }

        calendarCount.setText(date.toString("dd.MM.yyyy") + " — задач: " + QString::number(calendarList.count()));
        if (nearestDeadline.isValid())
        {
            nearestTask.setText("Ближайшая задача: " + nearestTitle + " — " + nearestDeadline.toString("dd.MM.yyyy, HH:mm"));
        }
        else
        {
            nearestTask.setText("Предстоящих задач нет");
        }
    }
    catch (const exception &error)
    {
        calendar.setDateTextFormat(QDate(), QTextCharFormat());
        calendarList.clear();
        calendarCount.setText(date.toString("dd.MM.yyyy"));
        nearestTask.clear();
        calendarMessage.setText(QString::fromUtf8(error.what()));
    }
}

void TasksWindow::showCompleted()
{
    completedTable.setRowCount(0);
    completedMessage.clear();
    try
    {
        for (const Task &task : allTasks)
        {
            if (task.done)
            {
                addTaskRow(completedTable, task);
            }
        }
        if (completedTable.rowCount() == 0)
        {
            completedMessage.setText("Выполненных задач нет");
        }
    }
    catch (const exception &error)
    {
        completedTable.setRowCount(0);
        completedMessage.setText(QString::fromUtf8(error.what()));
    }
}

void TasksWindow::showStatistics()
{
    try
    {
        TaskStatistics stats = countTasks(allTasks);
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
            server->changeLogin(newLogin.toStdString());
            loginName = newLogin;
            setWindowTitle("Kultask — " + loginName);
            accountLogin.setText("Логин: " + loginName);
            QMessageBox::information(this, "Учётная запись", "Логин изменён");
            return;
        }
        catch (const exception &error)
        {
            if (sessionEnded())
            {
                return;
            }
            QMessageBox::warning(this, "Ошибка", QString::fromUtf8(error.what()));
        }
    }
}

void TasksWindow::editPassword()
{
    QDialog dialog(this);
    dialog.setWindowTitle("Смена пароля");
    QLineEdit password;
    QLineEdit newPassword;
    password.setEchoMode(QLineEdit::Password);
    newPassword.setEchoMode(QLineEdit::Password);
    QPushButton *save = new QPushButton("Сохранить");
    save->setProperty("buttonRole", "primary");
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
            string currentPassword = password.text().toStdString();
            string changedPassword = newPassword.text().toStdString();
            server->changePassword(currentPassword, changedPassword);
            QMessageBox::information(this, "Учётная запись", "Пароль изменён");
            return;
        }
        catch (const exception &error)
        {
            if (sessionEnded())
            {
                return;
            }
            QMessageBox::warning(this, "Ошибка", QString::fromUtf8(error.what()));
        }
    }
}

void TasksWindow::deleteAccount()
{
    QDialog dialog(this);
    dialog.setWindowTitle("Удаление учётной записи");
    QLabel warning("Учётная запись и все её задачи, включая выполненные, будут удалены безвозвратно.");
    warning.setWordWrap(true);
    QLineEdit password;
    password.setEchoMode(QLineEdit::Password);
    QPushButton *remove = new QPushButton("Удалить");
    remove->setProperty("buttonRole", "danger");
    remove->setAutoDefault(false);
    QPushButton *cancel = new QPushButton("Отмена");
    cancel->setDefault(true);

    QFormLayout *form = new QFormLayout(&dialog);
    form->addRow(&warning);
    form->addRow("Текущий пароль", &password);
    form->addRow(remove, cancel);
    password.setFocus();

    connect(cancel, &QPushButton::clicked, &dialog, &QDialog::reject);
    connect(remove, &QPushButton::clicked, &dialog, &QDialog::accept);
    if (dialog.exec() != QDialog::Accepted)
    {
        return;
    }

    try
    {
        server->deleteUser(password.text().toStdString());
        accept();
    }
    catch (const exception &error)
    {
        if (!sessionEnded())
        {
            QMessageBox::warning(this, "Учётная запись не удалена", QString::fromUtf8(error.what()));
        }
    }
}
