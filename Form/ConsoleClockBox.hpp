/*
 * This file is part of PokeTimerPlus
 * "3DS clock / PokeGear clock (VC Crystal)": that clock's time to the tenth, apart from any timer. The player types the
 * HH:MM it shows and presses Minute changed as it ticks over; every Start notes the clock's time, to the ms.
 * "DS clock": the same, with the date, for the targets sent by PokeFinderPlus (Gen 5).
 */

#ifndef CONSOLECLOCKBOX_HPP
#define CONSOLECLOCKBOX_HPP

#include <Core/Util/ConsoleClock.hpp>
#include <QGroupBox>
#include <optional>

class QDateEdit;
class QLabel;
class QPushButton;
class QTimeEdit;
class QTimer;

class ConsoleClockBox : public QGroupBox
{
    Q_OBJECT
public:
    enum class Kind
    {
        ThreeDS, // and the PokeGear clock
        DS
    };

    explicit ConsoleClockBox(Kind kind, QWidget *parent = nullptr);
    // DS: the clock's time at atMs (Clock::nowMs), in seconds since 2000-01-01 (ClockTargets); nullopt until it is set.
    std::optional<double> time(double atMs) const;
    // Notes the clock's time of the timer's start (Clock::nowMs), if the clock is set.
    void setStart(double atMs);
    // The clock's time at the last start ("HH:MM:SS.mmm"), empty if the clock wasn't set then
    QString startText() const;

signals:
    void synced();

private:
    void refresh();
    ConsoleClock clock_;
    double syncDay_ = 0; // DS: 00:00 of the date shown at the sync, seconds since 2000-01-01
    QDateEdit *date_ = nullptr; // DS only
    QTimeEdit *shown_;
    QPushButton *sync_;
    QLabel *time_;
    QLabel *start_; // the help line until the clock is set
    QTimer *timer_;
    QString startText_;
};

#endif // CONSOLECLOCKBOX_HPP
