/*
 * This file is part of PokeTimerPlus
 */

#include "ConsoleClockBox.hpp"

#include <Core/Util/Clock.hpp>
#include <Core/Util/ClockTargets.hpp>
#include <PokePlusUi/Widgets.hpp>
#include <QDateEdit>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTime>
#include <QTimeEdit>
#include <QTimer>
#include <QVBoxLayout>

ConsoleClockBox::ConsoleClockBox(Kind kind, QWidget *parent) :
    QGroupBox(kind == Kind::DS ? tr("DS clock") : tr("3DS clock / PokeGear clock (VC Crystal)"), parent), timer_(new QTimer(this))
{
    auto *layout = new QVBoxLayout(this);

    auto *syncRow = new QHBoxLayout;
    shown_ = new QTimeEdit(QTime::currentTime());
    shown_->setDisplayFormat(QStringLiteral("HH:mm"));
    shown_->setToolTip(tr("The time the clock shows now"));
    sync_ = new QPushButton(tr("Minute changed"));
    sync_->setToolTip(tr("Press as the clock's minute ticks over"));
    sync_->setFocusPolicy(Qt::NoFocus); // Space stays the timer's Start / Stop
    time_ = new QLabel(QStringLiteral("--:--:--.-"));
    QFont mono = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    mono.setPointSize(20);
    mono.setBold(true);
    time_->setFont(mono);
    if (kind == Kind::DS)
    {
        date_ = new QDateEdit(QDate::currentDate());
        date_->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
        date_->setDateRange(QDate(2000, 1, 1), QDate(2099, 12, 31));
        date_->setToolTip(tr("The date the clock shows now"));
        syncRow->addWidget(date_);
    }
    syncRow->addWidget(shown_);
    syncRow->addWidget(sync_);
    syncRow->addStretch();
    layout->addLayout(syncRow);
    if (kind == Kind::DS)
    {
        layout->addWidget(time_); // no room beside the date
    }
    else
    {
        syncRow->addWidget(time_);
    }

    start_ = PokePlus::note(kind == Kind::DS
                                ? tr("For targets sent by PokeFinderPlus: type the time it shows, press Minute changed as it ticks over.")
                                : tr("Type the time it shows, press Minute changed as it ticks over: as exact as your press."));
    start_->setWordWrap(true);
    start_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(start_);

    timer_->setInterval(50);
    connect(timer_, &QTimer::timeout, this, &ConsoleClockBox::refresh);
    connect(sync_, &QPushButton::clicked, this, [this] {
        const bool first = !clock_.isSynced();
        clock_.syncRollover(shown_->time().hour(), shown_->time().minute(), Clock::nowMs());
        if (date_)
        {
            const QDate day = date_->date();
            syncDay_ = double(ClockTargets::dayOf(day.year(), unsigned(day.month()), unsigned(day.day())) * 86400);
            if (shown_->time().addSecs(60) < shown_->time()) // 23:59 -> 00:00
            {
                date_->setDate(day.addDays(1));
            }
        }
        shown_->setTime(shown_->time().addSecs(60));
        timer_->start();
        refresh();
        if (first)
        {
            start_->setText(date_ ? tr("Set it again if it drifts from the DS.") : tr("Start: none yet."));
        }
        emit synced();
    });
}

std::optional<double> ConsoleClockBox::time(double atMs) const
{
    return clock_.isSynced() ? std::optional<double>(syncDay_ + clock_.secondsSinceSyncDay(atMs)) : std::nullopt;
}

void ConsoleClockBox::setStart(double atMs)
{
    startText_.clear();
    if (clock_.isSynced())
    {
        startText_ = QString::fromStdString(ConsoleClock::format(clock_.secondsOfDay(atMs), 3));
        start_->setText(tr("Start: %1").arg(startText_));
    }
}

QString ConsoleClockBox::startText() const
{
    return startText_;
}

void ConsoleClockBox::refresh()
{
    if (clock_.isSynced())
    {
        time_->setText(QString::fromStdString(ConsoleClock::format(clock_.secondsOfDay(Clock::nowMs()))));
    }
}
