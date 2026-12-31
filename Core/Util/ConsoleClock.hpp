/*
 * This file is part of PokeTimerPlus
 * A clock to the tenth of a second (the 3DS's, or Crystal VC's PokeGear), from one sync: the player types the HH:MM it
 * shows and presses when its minute ticks over. As exact as that press (the player's reaction), whatever the game.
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
        baseSeconds_ = (hour * 60 + minute + 1) * 60.0; // 23:59 -> 86400: midnight of the next day
        atMs_ = atMs;
        synced_ = true;
    }

    bool isSynced() const
    {
        return synced_;
    }

    // Seconds since 00:00 of the day the console showed at the sync: goes on past 86400 on later days.
    double secondsSinceSyncDay(double nowMs) const
    {
        return baseSeconds_ + (nowMs - atMs_) / 1000.0;
    }

    // Seconds since the console's midnight, in [0, 86400).
    double secondsOfDay(double nowMs) const
    {
        double s = std::fmod(secondsSinceSyncDay(nowMs), SECONDS_PER_DAY);
        return s < 0 ? s + SECONDS_PER_DAY : s;
    }

    // "HH:MM:SS.t" (1 decimal) to "HH:MM:SS.ttt" (3), cut (not rounded), as the console would show it.
    static std::string format(double secondsOfDay, int decimals = 1)
    {
        decimals = decimals < 1 ? 1 : (decimals > 3 ? 3 : decimals);
        const long long scale = decimals == 1 ? 10 : (decimals == 2 ? 100 : 1000);
        const long long perDay = 86400 * scale;
        long long units = static_cast<long long>(std::floor(secondsOfDay * double(scale) + 1e-6));
        units = ((units % perDay) + perDay) % perDay;
        const long long secs = units / scale;
        char text[24];
        std::snprintf(text, sizeof(text), "%02d:%02d:%02d.%0*d", int(secs / 3600), int(secs / 60 % 60), int(secs % 60), decimals,
                      int(units % scale));
        return text;
    }

private:
    static constexpr double SECONDS_PER_DAY = 86400.0;
    double baseSeconds_ = 0;
    double atMs_ = 0;
    bool synced_ = false;
};

#endif // CONSOLECLOCK_HPP
