/*
 * This file is part of PokeTimerPlus and PokeFinderPlus: shared, identical (Core/Util/ClockTargets.hpp in both). Change both.
 * Gen 5 targets with a date and time, sent by PokeFinderPlus's searchers; PokeTimerPlus aims at them on the DS's clock.
 * One socket line, on PokeTimerPlus-XYTID:
 *   "clock-targets rows=<yyyyMMddHHmmss>,<advance>,<IV advance>,<Timer0, hex>,<buttons>,<Pokémon>;..."  -> "OK", "BUSY" or "ERROR"
 */

#ifndef CLOCKTARGETS_HPP
#define CLOCKTARGETS_HPP

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ClockTargets
{
    constexpr std::string_view HEAD = "clock-targets rows=";
    constexpr size_t MAX_ROWS = 100000; // a whole day of one species is far below; more is a search without filters

    struct Target
    {
        std::int64_t time = 0; // seconds since 2000-01-01 00:00:00 on the console's clock
        unsigned advance = 0;
        unsigned ivAdvance = 0;
        unsigned timer0 = 0;
        std::string buttons;
        std::string pokemon;

        bool operator==(const Target &) const = default;
    };

    /// Days since 2000-01-01
    inline std::int64_t dayOf(int year, unsigned month, unsigned day)
    {
        using namespace std::chrono;
        return (sys_days { std::chrono::year { year } / month / day } - sys_days { std::chrono::year { 2000 } / 1 / 1 }).count();
    }

    inline std::int64_t timeOf(int year, unsigned month, unsigned day, int hour, int minute, int second)
    {
        return dayOf(year, month, day) * 86400 + hour * 3600 + minute * 60 + second;
    }

    /// "2026-12-31"
    inline std::string dateText(std::int64_t time)
    {
        using namespace std::chrono;
        const std::int64_t day = time >= 0 ? time / 86400 : (time - 86399) / 86400;
        const year_month_day d { sys_days { std::chrono::year { 2000 } / 1 / 1 } + days { day } };
        char text[32];
        std::snprintf(text, sizeof(text), "%04d-%02u-%02u", int(d.year()), unsigned(d.month()), unsigned(d.day()));
        return text;
    }

    /// "17:54:46"
    inline std::string timeText(std::int64_t time)
    {
        const int s = int(((time % 86400) + 86400) % 86400);
        char text[32];
        std::snprintf(text, sizeof(text), "%02d:%02d:%02d", s / 3600, s / 60 % 60, s % 60);
        return text;
    }

    /// The line to send (no line break), rows in time order
    inline std::string line(std::vector<Target> targets)
    {
        std::stable_sort(targets.begin(), targets.end(), [](const Target &a, const Target &b) { return a.time < b.time; });
        auto clean = [](std::string text) { // the separators never come from a name
            std::replace_if(text.begin(), text.end(), [](char c) { return c == ',' || c == ';' || (c >= 0 && c < ' '); }, ' ');
            return text;
        };
        std::string out(HEAD);
        out.reserve(out.size() + targets.size() * 64);
        for (size_t i = 0; i < targets.size(); i++)
        {
            const Target &t = targets[i];
            for (char c : dateText(t.time) + timeText(t.time))
            {
                if (c >= '0' && c <= '9')
                {
                    out += c;
                }
            }
            char numbers[64];
            std::snprintf(numbers, sizeof(numbers), ",%u,%u,%X,", t.advance, t.ivAdvance, t.timer0);
            out += numbers;
            out += clean(t.buttons) + "," + clean(t.pokemon);
            if (i + 1 < targets.size())
            {
                out += ';';
            }
        }
        return out;
    }

    /// The targets in time order, or nullopt if the line isn't one (1 to MAX_ROWS rows, every field read in full)
    inline std::optional<std::vector<Target>> parse(std::string_view text)
    {
        if (text.substr(0, HEAD.size()) != HEAD)
        {
            return std::nullopt;
        }
        text.remove_prefix(HEAD.size());
        auto cut = [](std::string_view &from, char at) { // the text up to the separator; the rest stays in from
            const size_t end = from.find(at);
            const std::string_view part = from.substr(0, end);
            from = end == std::string_view::npos ? std::string_view() : from.substr(end + 1);
            return part;
        };
        auto number = [](std::string_view from, unsigned &value, int base = 10) {
            const auto [stop, error] = std::from_chars(from.data(), from.data() + from.size(), value, base);
            return !from.empty() && error == std::errc() && stop == from.data() + from.size();
        };
        std::vector<Target> targets;
        while (!text.empty())
        {
            std::string_view row = cut(text, ';');
            const std::string_view when = cut(row, ',');
            unsigned y, mo, d, h, mi, s;
            Target t;
            if (targets.size() == MAX_ROWS || when.size() != 14 || !number(when.substr(0, 4), y) || !number(when.substr(4, 2), mo)
                || !number(when.substr(6, 2), d) || !number(when.substr(8, 2), h) || !number(when.substr(10, 2), mi)
                || !number(when.substr(12, 2), s) || h > 23 || mi > 59 || s > 59 || !(std::chrono::year { int(y) } / mo / d).ok()
                || !number(cut(row, ','), t.advance) || !number(cut(row, ','), t.ivAdvance) || !number(cut(row, ','), t.timer0, 16))
            {
                return std::nullopt;
            }
            t.time = timeOf(int(y), mo, d, int(h), int(mi), int(s));
            t.buttons = cut(row, ',');
            t.pokemon = row;
            targets.push_back(std::move(t));
        }
        if (targets.empty())
        {
            return std::nullopt;
        }
        std::stable_sort(targets.begin(), targets.end(), [](const Target &a, const Target &b) { return a.time < b.time; });
        return targets;
    }

    /// The targets still to come: the next one that can be reached, and Skip
    class Queue
    {
    public:
        void set(std::vector<Target> targets) // in time order, as parse gives them
        {
            targets_ = std::move(targets);
            first_ = 0;
        }

        bool empty() const
        {
            return targets_.empty();
        }

        const std::vector<Target> &all() const
        {
            return targets_;
        }

        /// Index of the first target not skipped at or after this time, all().size() if none is left
        size_t next(double earliest) const
        {
            const auto it = std::lower_bound(targets_.begin(), targets_.end(), earliest,
                                             [](const Target &t, double time) { return double(t.time) < time; });
            return std::max(size_t(it - targets_.begin()), first_);
        }

        void skip(size_t index)
        {
            first_ = std::max(first_, std::min(index + 1, targets_.size()));
        }

    private:
        std::vector<Target> targets_;
        size_t first_ = 0; // every target before it was skipped
    };
}

#endif // CLOCKTARGETS_HPP
