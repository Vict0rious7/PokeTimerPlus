/*
 * This file is part of PokeTimerPlus
 */

#ifndef CLOCKTARGETSTEST_HPP
#define CLOCKTARGETSTEST_HPP

#include <QObject>

class ClockTargetsTest : public QObject
{
    Q_OBJECT
private slots:
    void lines();
    void badLines();
    void aDayAtOnce();
    void nextAndSkip();
    void phases();
    void secondHit();
    void clockPastMidnight();
};

#endif // CLOCKTARGETSTEST_HPP
