/*
 * This file is part of PokeTimerPlus
 * "3DS clock": the console's time to the tenth, apart from any timer. The player types the HH:MM the console shows
 * and presses Minute changed as it ticks over; Mark (and every Start) notes the time, Copy copies the last mark.
 */

#ifndef CONSOLECLOCKBOX_HPP
#define CONSOLECLOCKBOX_HPP

#include <Core/Util/ConsoleClock.hpp>
#include <QGroupBox>
#include <QStringList>

class QLabel;
class QPushButton;
class QTimeEdit;
class QTimer;

class ConsoleClockBox : public QGroupBox
{
    Q_OBJECT
public:
    explicit ConsoleClockBox(QWidget *parent = nullptr);
    // Notes the console time at atMs (Clock::nowMs) under that name, if the clock is set.
    void mark(const QString &name, double atMs, bool copy = false);

signals:
    void message(const QString &text);

private:
    void refresh();
    void showMarks();
    ConsoleClock clock_;
    QTimeEdit *shown_;
    QPushButton *sync_;
    QLabel *time_;
    QLabel *marks_; // the help line until the clock is set
    QPushButton *mark_, *copy_;
    QStringList names_, times_;
    QTimer *timer_;
};

#endif // CONSOLECLOCKBOX_HPP
