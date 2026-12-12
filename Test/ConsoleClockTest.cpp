/*
 * This file is part of PokeTimerPlus
 */

#include "ConsoleClockTest.hpp"

#include <Core/Util/ConsoleClock.hpp>
#include <QTest>

void ConsoleClockTest::rollover()
{
    ConsoleClock clock;
    QVERIFY(!clock.isSynced());
    // The console showed 12:34 and ticked over at t = 5000 ms: it is 12:35:00.0 then.
    clock.syncRollover(12, 34, 5000);
    QVERIFY(clock.isSynced());
    QCOMPARE(ConsoleClock::format(clock.secondsOfDay(5000)), std::string("12:35:00.0"));
    QCOMPARE(ConsoleClock::format(clock.secondsOfDay(5000 + 7350)), std::string("12:35:07.3"));
    QCOMPARE(ConsoleClock::format(clock.secondsOfDay(5000 + 61999)), std::string("12:36:01.9"));
    QCOMPARE(ConsoleClock::format(clock.secondsOfDay(4900)), std::string("12:34:59.9")); // just before the sync
    // Midnight wraps, both ways
    clock.syncRollover(23, 59, 0);
    QCOMPARE(ConsoleClock::format(clock.secondsOfDay(0)), std::string("00:00:00.0"));
    QCOMPARE(ConsoleClock::format(clock.secondsOfDay(-100)), std::string("23:59:59.9"));
    QCOMPARE(ConsoleClock::format(clock.secondsOfDay(3600 * 1000.0)), std::string("01:00:00.0"));
}

void ConsoleClockTest::format()
{
    QCOMPARE(ConsoleClock::format(0), std::string("00:00:00.0"));
    QCOMPARE(ConsoleClock::format(59.99), std::string("00:00:59.9")); // cut, never shown early
    QCOMPARE(ConsoleClock::format(0.3), std::string("00:00:00.3")); // 0.3 * 10 is 2.999… in doubles
    QCOMPARE(ConsoleClock::format(86399.95), std::string("23:59:59.9"));
    // The Start time, to the ms (or the hundredth)
    QCOMPARE(ConsoleClock::format(3600 + 61.4375, 3), std::string("01:01:01.437"));
    QCOMPARE(ConsoleClock::format(0.001, 3), std::string("00:00:00.001"));
    QCOMPARE(ConsoleClock::format(0.07, 2), std::string("00:00:00.07"));
    QCOMPARE(ConsoleClock::format(86399.9999, 3), std::string("23:59:59.999"));
}
