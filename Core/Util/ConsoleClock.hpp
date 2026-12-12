/*
 * This file is part of PokeTimerPlus
 * The console's clock to the tenth of a second, from one sync: the player types the HH:MM the console shows and
 * presses when its minute ticks over. As exact as that press (the player's reaction), whatever the game.
 */

#ifndef CONSOLECLOCK_HPP
#define CONSOLECLOCK_HPP

#include <cmath>
#include <cstdio>
#include <string>

class ConsoleClock
{
public:
    // At atMs (Clock::nowMs), the console showing hour:minute ticked over to the next minute (seconds = 0).
    void syncRollover(int hour, int minute, double atMs)
    {
        const int next = ((hour * 60 + minute + 1) % MINUTES_PER_DAY + MINUTES_PER_DAY) % MINUTES_PER_DAY;
        baseSeconds_ = next * 60.0;
        atMs_ = atMs;
        synced_ = true;
    }

    bool isSynced() const
    {
        return synced_;
    }

    // Seconds since the console's midnight, in [0, 86400).
    double secondsOfDay(double nowMs) const
    {
        double s = std::fmod(baseSeconds_ + (nowMs - atMs_) / 1000.0, SECONDS_PER_DAY);
        return s < 0 ? s + SECONDS_PER_DAY : s;
    }

    // "HH:MM:SS.t", cut (not rounded) to the tenth, as the console would show it.
    static std::string format(double secondsOfDay)
    {
        long long tenths = static_cast<long long>(std::floor(secondsOfDay * 10 + 1e-6));
        tenths = ((tenths % (TENTHS_PER_DAY)) + TENTHS_PER_DAY) % TENTHS_PER_DAY;
        const int t = int(tenths % 10);
        const long long secs = tenths / 10;
        char text[16];
        std::snprintf(text, sizeof(text), "%02d:%02d:%02d.%d", int(secs / 3600), int(secs / 60 % 60), int(secs % 60), t);
        return text;
    }

private:
    static constexpr int MINUTES_PER_DAY = 24 * 60;
    static constexpr double SECONDS_PER_DAY = 86400.0;
    static constexpr long long TENTHS_PER_DAY = 864000;
    double baseSeconds_ = 0;
    double atMs_ = 0;
    bool synced_ = false;
};

#endif // CONSOLECLOCK_HPP
