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
};

#endif // CONSOLECLOCKTEST_HPP
