/*
 * This file is part of PokeTimerPlus
 */

#include "ClockTargetsTest.hpp"

#include <Core/Timer/Calibrator.hpp>
#include <Core/Timer/Timers.hpp>
#include <Core/Util/ClockTargets.hpp>
#include <Core/Util/ConsoleClock.hpp>
#include <QElapsedTimer>
#include <QTest>

using ClockTargets::Target;
using ClockTargets::timeOf;

void ClockTargetsTest::lines()
{
    // The same line and rows as PokeFinderPlus's ClockTargetsTest
    const std::vector<Target> targets {
        { timeOf(2026, 12, 31, 17, 54, 46), 1, 0, 0xC74, "A + Select + Right", "Maractus" },
        { timeOf(2026, 12, 31, 17, 53, 15), 12, 3, 0xC75, "None", "Mr. Mime" },
    };
    const std::string line = ClockTargets::line(targets);
    QCOMPARE(line,
             std::string("clock-targets rows=20261231175315,12,3,C75,None,Mr. Mime;"
                         "20261231175446,1,0,C74,A + Select + Right,Maractus"));
    const auto read = ClockTargets::parse(line);
    QVERIFY(read.has_value());
    QCOMPARE(read->size(), size_t(2));
    QVERIFY(read->at(0) == targets[1]); // time order
    QVERIFY(read->at(1) == targets[0]);
    QCOMPARE(ClockTargets::dateText(read->at(1).time), std::string("2026-12-31"));
    QCOMPARE(ClockTargets::timeText(read->at(1).time), std::string("17:54:46"));
    // A separator inside a name can't break the row
    QVERIFY(ClockTargets::parse(ClockTargets::line({ { 0, 1, 0, 1, "A;B", "x,y\nz" } })).has_value());
    QCOMPARE(ClockTargets::dateText(timeOf(2028, 2, 29, 23, 59, 59) + 1), std::string("2028-03-01"));
}

void ClockTargetsTest::badLines()
{
    for (const char *line : { "clock-targets rows=", "clock-targets", "taps", "clock-targets rows=20261231175446,1,0,C74",
                              "clock-targets rows=20261331175446,1,0,C74,A,x", "clock-targets rows=20261231245446,1,0,C74,A,x",
                              "clock-targets rows=20260230175446,1,0,C74,A,x", "clock-targets rows=20261231175446,-1,0,C74,A,x",
                              "clock-targets rows=20261231175446,1,0,G,A,x", "clock-targets rows=2026123117544,1,0,C74,A,x",
                              "clock-targets rows=20261231175446,1,0,C74,A,x;;" })
    {
        const auto read = ClockTargets::parse(line);
        if (std::string(line) == "clock-targets rows=20261231175446,1,0,C74")
        {
            QVERIFY(read.has_value()); // no names: still a target
            continue;
        }
        QVERIFY2(!read.has_value(), line);
    }
}

void ClockTargetsTest::aDayAtOnce()
{
    std::vector<Target> targets;
    for (size_t i = 0; i < ClockTargets::MAX_ROWS; i++)
    {
        targets.push_back({ timeOf(2026, 12, 31, 0, 0, 0) + std::int64_t(i * 86399 / ClockTargets::MAX_ROWS), unsigned(i % 100), 0, 0xC74,
                            "A + Select + Right + Down", "Maractus" });
    }
    QElapsedTimer timer;
    timer.start();
    const std::string line = ClockTargets::line(targets);
    const auto read = ClockTargets::parse(line);
    qInfo("%zu rows, %.1f MB: written and read in %lld ms", targets.size(), double(line.size()) / 1e6, timer.elapsed());
    QVERIFY(read.has_value());
    QCOMPARE(read->size(), targets.size());
    ClockTargets::Queue queue;
    queue.set(*read);
    timer.restart();
    size_t sum = 0;
    for (int i = 0; i < 1000; i++)
    {
        sum += queue.next(double(timeOf(2026, 12, 31, 12, 0, 0) + i));
    }
    qInfo("1000 searches of the next target: %lld ms", timer.elapsed());
    QVERIFY(sum > 0);
    targets.push_back(targets.back());
    QVERIFY(!ClockTargets::parse(ClockTargets::line(targets)).has_value()); // over the limit
}

void ClockTargetsTest::nextAndSkip()
{
    const auto at = [](int minute, int second) { return timeOf(2026, 12, 31, 17, minute, second); };
    ClockTargets::Queue queue;
    QVERIFY(queue.empty());
    queue.set({ { at(53, 15) }, { at(54, 46) }, { at(54, 46), 2 }, { at(55, 56) } });
    // Victor's example: the first try is over a little after 17:54, and :46 can still be reached
    QCOMPARE(queue.next(double(at(53, 0))), size_t(0));
    QCOMPARE(queue.next(double(at(54, 4))), size_t(1));
    QCOMPARE(queue.next(double(at(54, 46))), size_t(1));
    QCOMPARE(queue.next(double(at(54, 46)) + 0.1), size_t(3));
    queue.skip(1); // the other target of the same second stays
    QCOMPARE(queue.next(double(at(54, 4))), size_t(2));
    queue.skip(2);
    QCOMPARE(queue.next(double(at(54, 4))), size_t(3));
    queue.skip(3);
    QCOMPARE(queue.next(double(at(54, 4))), size_t(4)); // none left
    queue.set({ { at(54, 46) } }); // a new list forgets the skips
    QCOMPARE(queue.next(double(at(54, 4))), size_t(0));
}

void ClockTargetsTest::phases()
{
    // The same beep as a typed second started on the minute change
    const Calibrator calibrator(59.8261, false, 3);
    const Gen5Calibration calibration { -95, 256, 0 };
    const double c = calibrator.calibrateToMilliseconds(calibration.calibration);
    for (int second = 5; second < 60; second++)
    {
        Gen5Targets typed;
        typed.targetSecond = second;
        QCOMPARE(Timers::clockPhase(second, c), Timers::gen5Phases(calibrator, typed, calibration)[0]);
    }
    // Minimum length 3 s with -95: second 5 is the first that can be reached, as when it is typed
    const double lead = Timers::clockLead(calibrator, c);
    QVERIFY(lead > 4 && lead <= 5);
    QVERIFY(Timers::clockPhase(lead, c) >= calibrator.minimumLength() - 1e-6);
    // Started 30.25 s later, the beep falls at the same moment
    QCOMPARE(30250 + Timers::clockPhase(46 - 30.25, c), Timers::clockPhase(46, c));
    QCOMPARE(Timers::clockLead(Calibrator(60, false, 0), 5000), 0.0);
}

void ClockTargetsTest::secondHit()
{
    QCOMPARE(Timers::clockSecondCalibration(46, 46), 0.0);
    QCOMPARE(Timers::clockSecondCalibration(46, 47), Timers::secondCalibration(46, 47));
    QCOMPARE(Timers::clockSecondCalibration(46, 44), Timers::secondCalibration(46, 44));
    QCOMPARE(Timers::clockSecondCalibration(59, 0), -500.0); // one second late, across the minute
    QCOMPARE(Timers::clockSecondCalibration(0, 59), 500.0);
}

void ClockTargetsTest::clockPastMidnight()
{
    ConsoleClock clock;
    clock.syncRollover(23, 59, 1000);
    QCOMPARE(clock.secondsSinceSyncDay(1000), 86400.0);
    QCOMPARE(clock.secondsSinceSyncDay(6000), 86405.0);
    QCOMPARE(clock.secondsSinceSyncDay(0), 86399.0);
    QCOMPARE(clock.secondsOfDay(6000), 5.0);
}
