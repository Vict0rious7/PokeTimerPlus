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

namespace
{
    constexpr int MARKS_SHOWN = 3;
}

ConsoleClockBox::ConsoleClockBox(QWidget *parent) : QGroupBox(tr("3DS clock"), parent), timer_(new QTimer(this))
{
    auto *layout = new QVBoxLayout(this);

    auto *syncRow = new QHBoxLayout;
    shown_ = new QTimeEdit(QTime::currentTime());
    shown_->setDisplayFormat(QStringLiteral("HH:mm"));
    shown_->setToolTip(tr("The time the 3DS shows (HOME menu, top screen)"));
    sync_ = new QPushButton(tr("Minute changed"));
    sync_->setToolTip(tr("Press as the 3DS's minute ticks over"));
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

    auto *markRow = new QHBoxLayout;
    mark_ = new QPushButton(tr("Mark"));
    mark_->setToolTip(tr("Note the 3DS time now and copy it (Start notes it too)"));
    copy_ = new QPushButton(tr("Copy"));
    copy_->setToolTip(tr("Copy the last mark"));
    marks_ = PokePlus::note(tr("Type the 3DS time, press Minute changed as it ticks over: as exact as your press."));
    marks_->setWordWrap(true);
    marks_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    markRow->addWidget(mark_);
    markRow->addWidget(copy_);
    markRow->addStretch();
    layout->addLayout(markRow);
    layout->addWidget(marks_);

    // Space stays the timer's Start / Stop, whatever was clicked last.
    for (QPushButton *b : { sync_, mark_, copy_ })
    {
        b->setFocusPolicy(Qt::NoFocus);
    }

    timer_->setInterval(50);
    connect(timer_, &QTimer::timeout, this, &ConsoleClockBox::refresh);
    connect(sync_, &QPushButton::clicked, this, [this] {
        const double now = Clock::nowMs();
        clock_.syncRollover(shown_->time().hour(), shown_->time().minute(), now);
        shown_->setTime(shown_->time().addSecs(60));
        timer_->start();
        refresh();
        if (names_.isEmpty())
        {
            showMarks();
        }
    });
    connect(mark_, &QPushButton::clicked, this, [this] { mark(tr("Mark"), Clock::nowMs(), true); });
    connect(copy_, &QPushButton::clicked, this, [this] {
        if (times_.isEmpty())
        {
            emit message(tr("No mark yet."));
            return;
        }
        PokePlus::copyToClipboard(times_.back());
        emit message(tr("Copied %1.").arg(times_.back()));
    });
    mark_->setEnabled(false);
    copy_->setEnabled(false);
}

void ConsoleClockBox::mark(const QString &name, double atMs, bool copy)
{
    if (!clock_.isSynced())
    {
        return;
    }
    const QString time = QString::fromStdString(ConsoleClock::format(clock_.secondsOfDay(atMs)));
    names_.append(name);
    times_.append(time);
    while (names_.size() > MARKS_SHOWN)
    {
        names_.removeFirst();
        times_.removeFirst();
    }
    showMarks();
    if (copy)
    {
        PokePlus::copyToClipboard(time);
        emit message(tr("Copied %1.").arg(time));
    }
}

void ConsoleClockBox::showMarks()
{
    QStringList parts;
    for (int i = 0; i < names_.size(); i++)
    {
        parts << QStringLiteral("%1 %2").arg(names_[i], times_[i]);
    }
    marks_->setText(parts.isEmpty() ? tr("No mark yet.") : parts.join(QStringLiteral(" · ")));
    copy_->setEnabled(!times_.isEmpty());
}

void ConsoleClockBox::refresh()
{
    if (!clock_.isSynced())
    {
        return;
    }
    time_->setText(QString::fromStdString(ConsoleClock::format(clock_.secondsOfDay(Clock::nowMs()))));
    mark_->setEnabled(true);
}
