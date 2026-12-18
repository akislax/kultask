#include "task_form.h"
#include "theme.h"
#include <QFormLayout>
#include <QMessageBox>
#include <QPushButton>
#include <exception>
#include <stdexcept>

using namespace std;

const QStringList priorities = {"Низкий", "Средний", "Высокий"};
const QStringList statuses = {"Не выполнена", "Выполнена"};
const QStringList repeats = {"Без повторения", "Каждый день", "Каждую неделю", "Каждый месяц", "Каждый год"};

TaskForm::TaskForm(QWidget *parent, Task &currentTask, const vector<string> &categories)
    : QDialog(parent), task(currentTask)
{
    const bool isNewTask = task.id == 0;
    if (isNewTask)
    {
        setWindowTitle("Добавить задачу");
    }
    else
    {
        setWindowTitle("Изменить задачу");
    }
    title.setText(QString::fromStdString(task.title));
    description.setPlainText(QString::fromStdString(task.description));
    description.setFixedHeight(90);

    category.setEditable(true);
    category.setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    category.setMinimumContentsLength(22);
    for (const string &name : categories)
    {
        category.addItem(QString::fromStdString(name));
    }
    category.setCurrentText(QString::fromStdString(task.category));
    priority.addItems(priorities);
    priority.setCurrentIndex(task.priority - 1);
    status.addItems(statuses);
    status.setCurrentIndex(task.done);
    repeat.addItems(repeats);
    repeat.setCurrentIndex(task.repeat);

    date.setCalendarPopup(true);
    QCalendarWidget *popup = date.calendarWidget();
    if (popup)
    {
        styleCalendar(*popup);
    }
    date.setDisplayFormat("dd.MM.yyyy");
    date.setDateRange(QDate(1, 1, 1), QDate(9999, 12, 31));
    time.setDisplayFormat("HH:mm");
    if (isNewTask)
    {
        date.setDate(QDate::currentDate());
        time.setTime(QTime(23, 59));
    }
    else
    {
        date.setDate(QDate(task.year, task.month, task.day));
        time.setTime(QTime(task.hour, task.minute));
    }

    QStringList tagList;
    for (const string &tag : task.tags)
    {
        QString text = QString::fromStdString(tag);
        if (text.contains(',') || text.contains('"') || text != text.trimmed())
        {
            text.replace("\"", "\"\"");
            text = '"' + text + '"';
        }
        tagList.append(text);
    }
    tags.setText(tagList.join(", "));
    tags.setPlaceholderText("Через запятую");
    tags.setToolTip("Тег с запятой заключите в кавычки. Кавычку внутри такого тега запишите дважды.");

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
        updated.repeat = repeat.currentIndex();
        updated.tags.clear();

        QStringList tagList;
        QString text = tags.text();
        QString part;
        bool quoted = false;
        bool wasQuoted = false;
        for (int i = 0; i <= text.size(); i++)
        {
            if (i == text.size() || (text[i] == ',' && !quoted))
            {
                if (quoted)
                {
                    throw runtime_error("Закройте кавычки в теге");
                }
                QString tag = part;
                if (!wasQuoted)
                {
                    tag = part.trimmed();
                }
                if (!tag.isEmpty() && !tagList.contains(tag, Qt::CaseInsensitive))
                {
                    tagList.append(tag);
                    updated.tags.push_back(tag.toStdString());
                }
                part.clear();
                wasQuoted = false;
                continue;
            }

            QChar symbol = text[i];
            if (quoted && symbol == '"')
            {
                if (i + 1 < text.size() && text[i + 1] == '"')
                {
                    part += '"';
                    i++;
                }
                else
                {
                    quoted = false;
                }
            }
            else if (!wasQuoted && symbol == '"' && part.trimmed().isEmpty())
            {
                part.clear();
                quoted = true;
                wasQuoted = true;
            }
            else if (wasQuoted && !quoted)
            {
                if (!symbol.isSpace())
                {
                    throw runtime_error("После кавычек поставьте запятую");
                }
            }
            else
            {
                part += symbol;
            }
        }

        checkTask(updated);
        setTaskDone(updated, status.currentIndex() == 1);
        task = updated;
        accept();
    }
    catch (const exception &error)
    {
        QMessageBox::warning(this, "Ошибка", QString::fromUtf8(error.what()));
    }
}
