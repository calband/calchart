#pragma once
/*
 * CalChartTypes.h
 * Primative types for CalChart.  All types in the CalChart namespace (and
 * sub namespaces) should be put here.  This should be a "leaf" header,
 * meaning it should depend on no other headers (except standard headers).
 */

/*
   Copyright (C) 1995-2011  Garrick Brian Meeker, Richard Michael Powell

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#include <chrono>
#include <functional>
#include <map>
#include <ranges>
#include <set>
#include <string>

namespace CalChart {

// error occurred on parsing.  First arg is what went wrong, second is the values that need to be fixed.
// return a string of what to try parsing.
using ContinuityParseCorrection_t
    = std::function<std::string(std::string const&, std::string const&, int line, int column)>;
using VersionMismatchNotice_t = std::function<bool(int, int)>;

struct ParseErrorHandlers {
    ContinuityParseCorrection_t mContinuityParseCorrectionHandler{};
    VersionMismatchNotice_t mVersionMismatchHandler{};
};

using MarcherIndex = unsigned;
using SelectionList = std::set<MarcherIndex>;

using Beats = unsigned;
using Tempo = unsigned; // tempo is in BPM
using Seconds = std::chrono::duration<float>; // duration in seconds with floating-point precision
using Fermatas
    = std::map<CalChart::Beats, CalChart::Seconds>; // Fermatas are additional timing adjustments to a specific beat.

// A sheet has a collection of info related to the timing of the beats:
// Tempo
// Fermatas (beat number to extra seconds)
using SheetBeatInfo = std::tuple<CalChart::Tempo, CalChart::Fermatas>;

// Fermatas in string form are of the form "beat=seconds,beat=seconds,..."
// This is a helper function to make sure transiton is consistent.
auto ToFermatas(std::string_view input) -> Fermatas;
auto ToString(Fermatas const& input) -> std::string;

using FileData = std::pair<std::vector<std::byte>, std::string>; // media bytes and filename

enum class MoveMode {
    Normal,
    ShapeLine,
    ShapeX,
    ShapeCross,
    ShapeRectangle,
    ShapeEllipse,
    ShapeDraw,
    MoveLine,
    MoveRotate,
    MoveShear,
    MoveReflect,
    MoveSize,
    MoveGenius,
};

}
