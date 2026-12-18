/*
 * This file is part of PokeTimerPlus
 * "3DS clock / PokeGear clock (VC Crystal)": that clock's time to the tenth, apart from any timer. The player types the
 * HH:MM it shows and presses Minute changed as it ticks over; every Start notes the clock's time, to the ms.
 */

#ifndef CONSOLECLOCKBOX_HPP
#define CONSOLECLOCKBOX_HPP

#include <Core/Util/ConsoleClock.hpp>
#include <QGroupBox>

class QLabel;
class QPushButton;
class QTimeEdit;
class QTimer;

class ConsoleClockBox : public QGroupBox
{
    Q_OBJECT
public:
    explicit ConsoleClockBox(QWidget *parent = nullptr);
    // Notes the clock's time of the timer's start (Clock::nowMs), if the clock is set.
    void setStart(double atMs);
    // The clock's time at the last start ("HH:MM:SS.mmm"), empty if the clock wasn't set then
    QString startText() const;

private:
    void refresh();
    ConsoleClock clock_;
    QTimeEdit *shown_;
    QPushButton *sync_;
    QLabel *time_;
    QLabel *start_; // the help line until the clock is set
    QTimer *timer_;
    QString startText_;
};

#endif // CONSOLECLOCKBOX_HPP
