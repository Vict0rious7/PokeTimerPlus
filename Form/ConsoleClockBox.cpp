/*
 * This file is part of PokeTimerPlus
 */

#include "ConsoleClockBox.hpp"

#include <Core/Util/Clock.hpp>
#include <PokePlusUi/Widgets.hpp>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTime>
#include <QTimeEdit>
#include <QTimer>
#include <QVBoxLayout>

ConsoleClockBox::ConsoleClockBox(QWidget *parent) :
    QGroupBox(tr("3DS clock / PokeGear clock (VC Crystal)"), parent), timer_(new QTimer(this))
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
    syncRow->addWidget(shown_);
    syncRow->addWidget(sync_);
    syncRow->addStretch();
    syncRow->addWidget(time_);
    layout->addLayout(syncRow);

    start_ = PokePlus::note(tr("Type the time it shows, press Minute changed as it ticks over: as exact as your press."));
    start_->setWordWrap(true);
    start_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(start_);

    timer_->setInterval(50);
    connect(timer_, &QTimer::timeout, this, &ConsoleClockBox::refresh);
    connect(sync_, &QPushButton::clicked, this, [this] {
        const bool first = !clock_.isSynced();
        clock_.syncRollover(shown_->time().hour(), shown_->time().minute(), Clock::nowMs());
        shown_->setTime(shown_->time().addSecs(60));
        timer_->start();
        refresh();
        if (first)
        {
            start_->setText(tr("Start: none yet."));
        }
    });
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
