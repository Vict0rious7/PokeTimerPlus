/*
 * This file is part of PokeTimerPlus
 * XY TID: how far the A press was off, from the ID you got. PokeTimerPlus only (not shared with PokeFinderPlus).
 *
 * Copyright (C) 2026 Vict0rious7. GPL-3.0-or-later (see LICENSE).
 */

#ifndef XYTIDHIT_HPP
#define XYTIDHIT_HPP

#include <Core/Gen6/XYTid.hpp>

namespace XYTidHit
{
    /**
     * @brief Frames the A press was off (+ late, - early), from the row whose ID you got and the row you aimed at (the
     * countdown aims at the middle of its window).
     *
     * A miss only says the press fell somewhere in the window of the row you got. You were aiming at the target, so the
     * press is taken at the edge of that window nearest the target: the smallest error the miss proves. Taking the middle
     * of that window instead overshoots by half of it (50 frames on a 100-frame window), and the calibration then swings
     * from one side of the target to the other (Victor's Y, 2026-12-10).
     */
    inline double errorFrames(const XYTid::Row &got, const XYTid::Row &aim)
    {
        if (got.advance == aim.advance)
        {
            return 0;
        }
        const double aimMiddle = aim.wait + aim.window / 2.0;
        if (got.wait < aim.wait)
        {
            return double(got.wait) + got.window - aimMiddle; // early: the end of its window
        }
        return double(got.wait) - aimMiddle; // late: the start of its window
    }
}

#endif // XYTIDHIT_HPP
