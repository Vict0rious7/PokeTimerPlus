/*
 * This file is part of PokeTimerPlus
 * Stretch taps for PokeFinderPlus's Field TinyMT (Gen 6): while a 3DS continuous timer runs, Space notes the frame of each
 * stretch of the player's character. Two socket lines, on PokeTimerPlus-XYTID:
 *   PokeFinderPlus sends "taps"   -> "taps start=<HH:MM:SS.mmm or -> now=<frame> frames=<f1>,<f2>,..." (timer frames, 1 decimal)
 *   PokeFinderPlus sends "targets frames=<f1>,<f2>,..." -> the frames become targets of the running timer ("OK", "BUSY" if none runs)
 * Same lines in PokeFinderPlus (Core/Gen6/StretchTaps.hpp): change both.
 */

#ifndef STRETCHTAPS_HPP
#define STRETCHTAPS_HPP

#include <cstdio>
#include <cstdlib>
#include <optional>
#include <string>
#include <vector>

namespace StretchTaps
{
    inline std::string tapsLine(const std::string &start, double now, const std::vector<double> &frames)
    {
        char nowText[32];
        std::snprintf(nowText, sizeof(nowText), " now=%.1f", now);
        std::string line = "taps start=" + (start.empty() ? std::string("-") : start) + nowText + " frames=";
        for (size_t i = 0; i < frames.size(); i++)
        {
            char text[32];
            std::snprintf(text, sizeof(text), "%s%.1f", i ? "," : "", frames[i]);
            line += text;
        }
        return line;
    }

    /// "targets frames=a,b,c": the frames, or nullopt if the line is not one (at most 64, each in 1 ... 10,000,000)
    inline std::optional<std::vector<double>> parseTargets(const std::string &line)
    {
        const std::string head = "targets frames=";
        if (line.rfind(head, 0) != 0)
        {
            return std::nullopt;
        }
        std::vector<double> frames;
        size_t pos = head.size();
        while (pos < line.size())
        {
            size_t end = line.find(',', pos);
            if (end == std::string::npos)
            {
                end = line.size();
            }
            const std::string item = line.substr(pos, end - pos);
            char *stop = nullptr;
            const double value = std::strtod(item.c_str(), &stop);
            if (item.empty() || stop != item.c_str() + item.size() || !(value >= 1 && value <= 1e7))
            {
                return std::nullopt;
            }
            frames.push_back(value);
            pos = end + 1;
        }
        if (frames.empty() || frames.size() > 64)
        {
            return std::nullopt;
        }
        return frames;
    }
}

#endif // STRETCHTAPS_HPP
