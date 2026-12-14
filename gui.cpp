#include "gui.h"
#include "auth.h"
#include "calendar.h"
#include "reports.h"
#include <QApplication>
#include <QBrush>
#include <QColor>
#include <QDataStream>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QFormLayout>
#include <QFrame>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QItemSelectionModel>
#include <QMessageBox>
#include <QPalette>
#include <QPushButton>
#include <QScrollArea>
#include <QTextCharFormat>
#include <QVBoxLayout>
#include <exception>
#include <stdexcept>
#include <vector>

using namespace std;

const QStringList priorities = {"Низкий", "Средний", "Высокий"};
const QStringList statuses = {"Не выполнена", "Выполнена"};
const QStringList repeats = {"Без повторения", "Каждый день", "Каждую неделю", "Каждый месяц", "Каждый год"};
const QColor successTint("#263E36");
const QColor warningTint("#443823");
const QColor dangerTint("#472E34");
const QColor upcomingTint("#365475");
const Qt::WindowFlags mainWindowFlags = Qt::Window | Qt::WindowTitleHint | Qt::WindowSystemMenuHint | Qt::WindowMinimizeButtonHint | Qt::WindowCloseButtonHint;

void applyTheme(QApplication &app)
{
    app.setStyle("Fusion");
    QFont font = app.font();
    font.setPixelSize(14);
    app.setFont(font);
    const QColor textColor("#EEF0F4");
    const QColor mutedText("#A7AFBA");
    const QColor buttonColor("#2C3037");
    QPalette palette = app.palette();
    palette.setColor(QPalette::Window, QColor("#1C1E22"));
    palette.setColor(QPalette::WindowText, textColor);
    palette.setColor(QPalette::Text, textColor);
    palette.setColor(QPalette::ButtonText, textColor);
    palette.setColor(QPalette::Button, buttonColor);
    palette.setColor(QPalette::Base, QColor("#1E2126"));
    palette.setColor(QPalette::AlternateBase, QColor("#25282E"));
    palette.setColor(QPalette::Mid, QColor("#3D434D"));
    palette.setColor(QPalette::Highlight, upcomingTint);
    palette.setColor(QPalette::HighlightedText, QColor("#F5F8FC"));
    palette.setColor(QPalette::PlaceholderText, mutedText);
    palette.setColor(QPalette::ToolTipBase, buttonColor);
    palette.setColor(QPalette::ToolTipText, textColor);
    palette.setColor(QPalette::Link, QColor("#A6C8F6"));
    palette.setColor(QPalette::Disabled, QPalette::WindowText, mutedText);
    palette.setColor(QPalette::Disabled, QPalette::Text, mutedText);
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, mutedText);
    app.setPalette(palette);

    app.setStyleSheet(R"(
        QFrame#loginPanel, QLabel#accountLogin {
            background: #23262B;
            border: 1px solid palette(mid);
            border-radius: 10px;
        }
        QLabel#accountLogin { padding: 14px; font-weight: bold; }

        QPushButton, QLineEdit, QPlainTextEdit, QComboBox {
            border: 1px solid palette(mid);
            border-radius: 6px;
        }
        QPushButton { background: palette(button); padding: 7px 12px; }
        QPushButton:enabled:hover, QComboBox:enabled:hover { background: #383E47; }
        QPushButton:enabled:pressed { background: #24282F; }
        QPushButton[buttonRole="primary"] {
            background: #A6C8F6;
            color: #172433;
            border-color: #A6C8F6;
            font-weight: bold;
        }
        QPushButton[buttonRole="primary"]:hover { background: #BBD7FA; }
        QPushButton[buttonRole="primary"]:pressed { background: #90B5E5; }
        QPushButton[buttonRole="danger"] {
            background: #3B282D;
            color: #F7C1C8;
            border-color: #6A424A;
        }
        QPushButton[buttonRole="danger"]:hover { background: #51343C; }
        QPushButton[buttonRole="danger"]:pressed { background: #302126; }
        QPushButton:disabled, QPushButton[buttonRole="danger"]:disabled, QComboBox:disabled {
            background: #25282E; color: #A7AFBA; border-color: palette(mid);
        }
        QPushButton:focus, QLineEdit:focus, QPlainTextEdit:focus, QComboBox:focus {
            border-color: #A6C8F6;
        }
        QPushButton[buttonRole="primary"]:focus { border-color: #F5F8FC; }
        QLineEdit, QPlainTextEdit { background: palette(base); padding: 7px 9px; }
        QAbstractSpinBox { min-height: 30px; }
        QComboBox {
            background: palette(button);
            padding: 7px 25px 7px 12px;
        }
        QComboBox::drop-down {
            border: none;
            width: 25px;
        }
        QComboBox QLineEdit, QAbstractSpinBox QLineEdit {
            background: transparent;
            border: none;
            padding: 0;
        }

        QTabWidget::pane { background: #23262B; border: 1px solid palette(mid); }
        QTabBar::tab {
            background: palette(window);
            color: #A7AFBA;
            padding: 9px 16px;
            border: 1px solid transparent;
            border-top-left-radius: 6px;
            border-top-right-radius: 6px;
        }
        QTabBar::tab:hover { background: #2C3037; color: #EEF0F4; }
        QTabBar::tab:selected {
            background: #23262B;
            color: #EEF0F4;
            border-color: palette(mid);
            border-bottom: 2px solid #A6C8F6;
        }

        QTableWidget, QListWidget, QScrollArea#statisticsArea { border: 1px solid palette(mid); }
        QTableWidget { gridline-color: #343942; }
        QTableWidget QHeaderView::section, QTableWidget QTableCornerButton::section {
            background: #2C3037;
            color: #DCE1E8;
            border: none;
            border-right: 1px solid #3D434D;
            border-bottom: 1px solid #3D434D;
            padding: 6px 8px;
        }
        QTableWidget QHeaderView::section:horizontal { font-weight: bold; }
    )");
}

static void styleCalendar(QCalendarWidget &calendar)
{
    QTextCharFormat weekend = calendar.weekdayTextFormat(Qt::Saturday);
    weekend.setForeground(QColor("#F1B5BD"));
    calendar.setWeekdayTextFormat(Qt::Saturday, weekend);
    calendar.setWeekdayTextFormat(Qt::Sunday, weekend);
}

static void setupTable(QTableWidget &table)
{
    table.setColumnCount(9);
    table.setHorizontalHeaderLabels({"ID", "Название", "Категория", "Приоритет", "Срок", "Состояние", "Повторение", "Теги", "Описание"});
    table.setSelectionBehavior(QAbstractItemView::SelectRows);
    table.setEditTriggers(QAbstractItemView::NoEditTriggers);
    table.setAlternatingRowColors(true);
    table.setWordWrap(true);
    table.verticalHeader()->setMinimumSectionSize(34);
    table.verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table.horizontalHeader()->setStretchLastSection(true);
    table.setColumnWidth(0, 55);
    table.setColumnWidth(1, 170);
    table.setColumnWidth(2, 115);
    table.setColumnWidth(3, 105);
    table.setColumnWidth(4, 145);
    table.setColumnWidth(5, 145);
    table.setColumnWidth(6, 145);
    table.setColumnWidth(7, 160);
    table.setColumnWidth(8, 150);
    table.setColumnHidden(0, true);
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
        QString::number(task.id),
        QString::fromStdString(task.title),
        QString::fromStdString(task.category),
        priorities[priorityIndex],
        srokZadachi(task).toString("dd.MM.yyyy HH:mm"),
        statuses[task.done],
        repeats[task.repeatType],
        tags.join(", "),
        QString::fromStdString(task.description)
    };
    int row = table.rowCount();
    table.insertRow(row);
    for (int column = 0; column < table.columnCount(); column++)
    {
        QTableWidgetItem *item = new QTableWidgetItem(cells[column]);
        item->setToolTip(cells[column]);
        table.setItem(row, column, item);
    }

    const QColor priorityColors[] = {successTint, warningTint, dangerTint};
    table.item(row, 3)->setBackground(QBrush(priorityColors[priorityIndex]));
    if (task.done)
    {
        table.item(row, 5)->setBackground(QBrush(successTint));
    }
    else if (prosrochena(task, QDateTime::currentDateTime()))
    {
        table.item(row, 4)->setBackground(QBrush(dangerTint));
    }
}

TaskForm::TaskForm(QWidget *parent, Task &currentTask, const QStringList &categories)
    : QDialog(parent), task(currentTask)
{
    const bool isNewTask = task.id == 0;
    setWindowTitle(isNewTask ? "Добавить задачу" : "Изменить задачу");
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
    if (QCalendarWidget *popup = date.calendarWidget())
    {
        styleCalendar(*popup);
    }
    date.setDisplayFormat("dd.MM.yyyy");
    date.setDateRange(QDate(1, 1, 1), QDate(9999, 12, 31));
    date.setDate(isNewTask ? QDate::currentDate() : taskDate(task));
    time.setDisplayFormat("HH:mm");
    time.setTime(isNewTask ? QTime(23, 59) : QTime(task.hour, task.minute));

    QStringList tagList;
    for (const string &tag : task.tags)
    {
        tagList.append(QString::fromStdString(tag));
    }
    tags.setText(tagList.join(", "));
    tags.setPlaceholderText("Через запятую");

    QPushButton *save = new QPushButton("Сохранить");
    save->setProperty("buttonRole", "primary");
    QPushButton *cancel = new QPushButton("Отмена");
    QFormLayout *form = new QFormLayout(this);
    form->setContentsMargins(20, 20, 20, 20);
    form->setSpacing(10);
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
        QDate deadlineDate = date.date();
        QTime deadlineTime = time.time();
        updated.day = deadlineDate.day();
        updated.month = deadlineDate.month();
        updated.year = deadlineDate.year();
        updated.hour = deadlineTime.hour();
        updated.minute = deadlineTime.minute();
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
    : QDialog(nullptr, mainWindowFlags), ownerId(userId), loginName(login)
{
    QDir dir(dataDir);
    fileName = dir.filePath("tasks.dat");
    completedFile = dir.filePath("completed.dat");
    usersFile = dir.filePath("users.dat");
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

    connect(logout, &QPushButton::clicked, this, &QDialog::accept);
    connect(exit, &QPushButton::clicked, this, &QDialog::reject);
    connect(&tabs, &QTabWidget::currentChanged, this, &TasksWindow::changeTab);
    obnovitTablicu("");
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

    connect(&actions, &QButtonGroup::idClicked, this, &TasksWindow::changeTask);
    connect(&table, &QTableWidget::itemSelectionChanged, &actions, [this] { updateTaskButtons(); });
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
    connect(today, &QPushButton::clicked, this, [this] {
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
    QPushButton *save = new QPushButton("Сформировать второй файл");
    save->setProperty("buttonRole", "primary");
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

void TasksWindow::changeTab(int tab)
{
    currentDateLabel.setText(QDate::currentDate().toString("dd.MM.yyyy"));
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
    QString details;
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

        QFile file(fileName);
        openTaskFile(file);
        QDataStream input(&file);
        input.setVersion(QDataStream::Qt_6_0);
        vector<Task> sortedTasks;
        bool hasOwnTasks = false;
        while (readTask(input, task))
        {
            if (task.ownerId != ownerId)
            {
                continue;
            }
            hasOwnTasks = true;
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
        if (file.error() != QFileDevice::NoError)
        {
            throw runtime_error("Не удалось прочитать файл задач");
        }
        if (sortBy != 0)
        {
            sortTasks(sortedTasks, sortBy, sortDirection.currentIndex() == 0);
            for (const Task &sortedTask : sortedTasks)
            {
                addTaskRow(table, sortedTask);
            }
        }

        if (table.rowCount() == 0)
        {
            if (!hasOwnTasks)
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
        table.setRowCount(0);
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

void TasksWindow::addTask()
{
    try
    {
        Task task;
        TaskForm form(this, task, getCategories(fileName, ownerId));
        if (form.exec() != QDialog::Accepted)
        {
            message.setText("Операция отменена");
            return;
        }
        saveNewTask(fileName, ownerId, task);
        obnovitTablicu("Задача добавлена");
    }
    catch (const exception &error)
    {
        QMessageBox::warning(this, "Ошибка", QString::fromUtf8(error.what()));
    }
}

void TasksWindow::changeTask(int action)
{
    if (action == Add)
    {
        addTask();
        return;
    }

    try
    {
        vector<int> ids;
        for (const QModelIndex &row : table.selectionModel()->selectedRows(0))
        {
            ids.push_back(table.item(row.row(), 0)->text().toInt());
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

        if (ids.size() != 1)
        {
            message.setText("Выберите одну задачу");
            return;
        }
        Task task;
        if (!findTask(fileName, ids.front(), ownerId, task))
        {
            obnovitTablicu("");
            message.setText("Задача не найдена");
            return;
        }

        if (action == Edit)
        {
            TaskForm form(this, task, getCategories(fileName, ownerId));
            if (form.exec() != QDialog::Accepted)
            {
                message.setText("Операция отменена");
                return;
            }
        }

        if (action == Copy)
        {
            saveNewTask(fileName, ownerId, task);
            obnovitTablicu("Создана копия задачи");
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

void TasksWindow::showCalendar()
{
    const QDate date = calendar.selectedDate();
    const QDateTime now = QDateTime::currentDateTime();
    QDateTime nearestDeadline;
    QString nearestTitle;
    calendar.setDateTextFormat(QDate(), QTextCharFormat());
    calendarList.clear();
    calendarMessage.clear();
    currentDateLabel.setText(now.date().toString("dd.MM.yyyy"));

    try
    {
        QFile file(fileName);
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

            QDate day = taskDate(task);
            bool overdue = prosrochena(task, now);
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
            QDateTime deadline = srokZadachi(task);
            if (!nearestDeadline.isValid() || deadline < nearestDeadline)
            {
                nearestDeadline = deadline;
                nearestTitle = QString::fromStdString(task.title);
            }
        }

        if (file.error() != QFileDevice::NoError)
        {
            throw runtime_error("Не удалось прочитать файл задач");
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

void TasksWindow::showCompleted(const QString &result)
{
    completedTable.setRowCount(0);
    try
    {
        QFile file(completedFile);
        bool hasCompleted = openTaskFile(file, true);
        QDataStream input(&file);
        input.setVersion(QDataStream::Qt_6_0);
        Task task;
        while (hasCompleted && readTask(input, task))
        {
            if (task.ownerId == ownerId && task.done)
            {
                addTaskRow(completedTable, task);
            }
        }

        if (hasCompleted && file.error() != QFileDevice::NoError)
        {
            throw runtime_error("Не удалось прочитать файл выполненных задач");
        }
        completedMessage.setText(result);
        if (result.isEmpty() && completedTable.rowCount() == 0)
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

void TasksWindow::saveCompleted()
{
    try
    {
        const bool hasDoneTasks = sozdatOtchet(fileName, completedFile, ownerId);
        if (hasDoneTasks)
        {
            showCompleted("Второй файл сформирован");
        }
        else
        {
            showCompleted("Выполненных задач нет. Второй файл обновлён");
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
            setWindowTitle("Kultask — " + loginName);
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
        deleteUser(usersFile, fileName, completedFile, ownerId, password.text().toStdString());
        accept();
    }
    catch (const exception &error)
    {
        QMessageBox::warning(this, "Учётная запись не удалена", QString::fromUtf8(error.what()));
        if (hasPendingUserDeletion(QFileInfo(usersFile).absolutePath()))
        {
            reject();
        }
    }
}

LoginForm::LoginForm(QWidget *parent, bool isRegistration, const QString &fileName)
    : QDialog(parent, parent ? Qt::WindowFlags() : mainWindowFlags), usersFile(fileName), registration(isRegistration)
{
    setWindowTitle(registration ? "Регистрация" : "Kultask");
    resize(440, 480);

    QLabel *appTitle = new QLabel("Kultask");
    QFont titleFont = appTitle->font();
    titleFont.setPixelSize(30);
    titleFont.setBold(true);
    appTitle->setFont(titleFont);
    QLabel *loginLabel = new QLabel("Логин");
    QLabel *passwordLabel = new QLabel("Пароль");
    loginLabel->setBuddy(&login);
    passwordLabel->setBuddy(&password);
    login.setPlaceholderText("Введите логин");
    password.setPlaceholderText("Введите пароль");
    password.setEchoMode(QLineEdit::Password);

    QPushButton *submit = new QPushButton(registration ? "Зарегистрироваться" : "Войти");
    QPushButton *second = new QPushButton(registration ? "Отмена" : "Регистрация");
    submit->setProperty("buttonRole", "primary");
    submit->setMinimumHeight(42);
    second->setMinimumHeight(40);
    submit->setDefault(true);

    QFrame *panel = new QFrame;
    panel->setObjectName("loginPanel");
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(36, 24, 36, 24);
    layout->addStretch();
    layout->addWidget(panel);
    layout->addStretch();

    QVBoxLayout *form = new QVBoxLayout(panel);
    form->setContentsMargins(28, 24, 28, 24);
    form->setSpacing(8);
    form->addWidget(appTitle, 0, Qt::AlignHCenter);
    form->addSpacing(12);
    form->addWidget(loginLabel);
    form->addWidget(&login);
    form->addSpacing(4);
    form->addWidget(passwordLabel);
    form->addWidget(&password);
    form->addSpacing(8);
    form->addWidget(submit);
    form->addWidget(second);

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
        }
        if (!registration && ownerId == 0)
        {
            QMessageBox::warning(this, "Вход", "Неверный логин или пароль");
            password.clear();
            password.setFocus();
            return;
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

static bool showMainWindow(QDialog &window)
{
    QEventLoop loop;
    QObject::connect(&window, &QDialog::finished, &loop, &QEventLoop::quit);
    window.show();
    loop.exec();
    return window.result() == QDialog::Accepted;
}

void showLogin(const QString &dataDir)
{
    QString usersFile = QDir(dataDir).filePath("users.dat");
    while (true)
    {
        LoginForm login(nullptr, false, usersFile);
        if (!showMainWindow(login) || login.ownerId <= 0)
        {
            return;
        }

        TasksWindow tasks(dataDir, login.loginName, login.ownerId);
        if (!showMainWindow(tasks))
        {
            return;
        }
    }
}
