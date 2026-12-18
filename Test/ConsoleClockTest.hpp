/*
 * This file is part of PokeTimerPlus
 */

#ifndef CONSOLECLOCKTEST_HPP
#define CONSOLECLOCKTEST_HPP

#include <QObject>

class ConsoleClockTest : public QObject
{
    Q_OBJECT
private slots:
    void rollover();
    void format();
    void stretchTapsLines(); // Field TinyMT socket lines (Core/Util/StretchTaps.hpp)
};

#endif // CONSOLECLOCKTEST_HPP
