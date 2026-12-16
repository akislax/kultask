#pragma once
#include <QColor>
#include <QtCore/Qt>

class QApplication;
class QCalendarWidget;

extern const QColor successTint;
extern const QColor warningTint;
extern const QColor dangerTint;
extern const QColor upcomingTint;
extern const Qt::WindowFlags mainWindowFlags;

void applyTheme(QApplication &app);
void styleCalendar(QCalendarWidget &calendar);
