#include "theme.h"
#include <QApplication>
#include <QCalendarWidget>
#include <QFont>
#include <QPalette>
#include <QTextCharFormat>

const QColor successTint("#263E36");
const QColor warningTint("#443823");
const QColor dangerTint("#472E34");
const QColor upcomingTint("#365475");
const Qt::WindowFlags mainWindowFlags = Qt::Window | Qt::WindowTitleHint | Qt::WindowSystemMenuHint | Qt::WindowMinimizeButtonHint | Qt::WindowCloseButtonHint;

// настраиваем цвета, шрифт и оформление приложения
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

// выделяем выходные дни
void styleCalendar(QCalendarWidget &calendar)
{
    QTextCharFormat weekend = calendar.weekdayTextFormat(Qt::Saturday);
    weekend.setForeground(QColor("#F1B5BD"));
    calendar.setWeekdayTextFormat(Qt::Saturday, weekend);
    calendar.setWeekdayTextFormat(Qt::Sunday, weekend);
}
