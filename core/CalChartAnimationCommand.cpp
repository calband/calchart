/*
 * animate.cpp
 * Classes for animating shows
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

#include "CalChartAnimationCommand.h"
#include "CalChartDrawCommand.h"
#include "CalChartRanges.h"
#include "viewer_translate.h"
#include <nlohmann/json.hpp>

namespace CalChart::Animate {

template <typename Command>
concept CommandT = requires(Command cmd, Beats beats) {
    { cmd.End() } -> std::convertible_to<Coord>;
    { cmd.PositionAtBeat(beats) } -> std::convertible_to<Coord>;
    { cmd.FacingDirectionAtBeat(beats) } -> std::convertible_to<CalChart::Degree>;
    { cmd.MotionDirectionAtBeat(beats) } -> std::convertible_to<CalChart::Degree>;
    { cmd.NumBeats() } -> std::convertible_to<Beats>;
    { cmd.StepStyle() } -> std::convertible_to<MarchingStyle>;
    { cmd.GenCC_DrawCommand() } -> std::convertible_to<Draw::DrawCommand>;
    { cmd.toOnlineViewerJSON() } -> std::convertible_to<nlohmann::json>;
    { cmd.WithBeats(beats) } -> std::convertible_to<Command>;
};

static_assert(CommandT<CommandStill>);
static_assert(CommandT<CommandMove>);
static_assert(CommandT<CommandRotate>);

auto End(Command const& cmd) -> Coord
{
    return std::visit([](auto arg) { return arg.End(); }, cmd);
}

auto PositionAtBeat(Command const& cmd, Beats beats) -> Coord
{
    return std::visit([beats](auto arg) { return arg.PositionAtBeat(beats); }, cmd);
}

auto FacingDirectionAtBeat(Command const& cmd, Beats beats) -> CalChart::Degree
{
    return std::visit([beats](auto arg) { return arg.FacingDirectionAtBeat(beats); }, cmd);
}

auto MotionDirectionAtBeat(Command const& cmd, Beats beats) -> CalChart::Degree
{
    return std::visit([beats](auto arg) { return arg.MotionDirectionAtBeat(beats); }, cmd);
}

auto NumBeats(Command const& cmd) -> Beats
{
    return std::visit([](auto arg) { return arg.NumBeats(); }, cmd);
}

auto StepStyle(Command const& cmd) -> MarchingStyle
{
    return std::visit([](auto arg) { return arg.StepStyle(); }, cmd);
}

auto GenCC_DrawCommand(Command const& cmd) -> Draw::DrawCommand
{
    return std::visit([](auto arg) { return arg.GenCC_DrawCommand(); }, cmd);
}

auto WithBeats(Command const& cmd, Beats beats) -> Command
{
    return std::visit([beats](auto arg) { return Command{ arg.WithBeats(beats) }; }, cmd);
}

auto toOnlineViewerJSON(Command const& cmd) -> nlohmann::json
{
    return std::visit([](auto arg) { return arg.toOnlineViewerJSON(); }, cmd);
}

auto CommandStill::GenCC_DrawCommand() const -> Draw::DrawCommand
{
    return Draw::Ignore{};
}

auto CommandStill::toOnlineViewerJSON() const -> nlohmann::json
{
    auto start = mStart;

    nlohmann::json j;
    j["type"] = [&]() {
        switch (mStyle) {
        case Style::MarkTime:
            return "mark";
        case Style::StandAndPlay:
            return "stand";
        case Style::Close:
            return "close";
        }
        return "close";
    }();
    j["beats"] = static_cast<double>(NumBeats());
    j["facing"] = ToOnlineViewer::angle(FacingDirectionAtBeat(0));
    j["x"] = ToOnlineViewer::xPosition(start.x);
    j["y"] = ToOnlineViewer::yPosition(start.y);
    return j;
}

auto CommandMove::PositionAtBeat(unsigned beat) const -> Coord
{
    auto start = mStart;
    auto numBeats = NumBeats();

    if (numBeats == 0) {
        return start;
    }
    return start + (mMovement * beat) / numBeats;
}

auto CommandMove::GenCC_DrawCommand() const -> Draw::DrawCommand
{
    auto start = mStart;
    return Draw::Line{ start, start + mMovement };
}

auto CommandMove::toOnlineViewerJSON() const -> nlohmann::json
{
    auto start = mStart;
    nlohmann::json j;

    j["type"] = "even";
    j["beats"] = static_cast<double>(NumBeats());
    j["beats_per_step"] = static_cast<double>(1);
    j["x1"] = ToOnlineViewer::xPosition(start.x);
    j["y1"] = ToOnlineViewer::yPosition(start.y);
    j["x2"] = ToOnlineViewer::xPosition(start.x + mMovement.x);
    j["y2"] = ToOnlineViewer::yPosition(start.y + mMovement.y);
    j["facing"] = ToOnlineViewer::angle(MotionDirectionAtBeat(0));
    return j;
}

CommandRotate::CommandRotate(
    unsigned beats,
    Coord cntr,
    double radius,
    CalChart::Degree ang1,
    CalChart::Degree ang2,
    bool backwards)
    : CommandRotate{
        Coord{ RoundToCoordUnits(cntr.x + cos(ang1) * radius), RoundToCoordUnits(cntr.y - sin(ang1) * radius) },
        beats,
        cntr,
        radius,
        ang1,
        ang2,
        backwards ? CalChart::Degree::West() : CalChart::Degree::East()
    }
{
}

auto CommandRotate::End() const -> Coord
{
    auto start = Coord{};
    start.x += RoundToCoordUnits(mOrigin.x + cos(mAngEnd) * mRadius);
    start.y += RoundToCoordUnits(mOrigin.y - sin(mAngEnd) * mRadius);
    return start;
}

auto CommandRotate::PositionAtBeat(unsigned beat) const -> Coord
{
    auto numBeats = NumBeats();
    auto curr_ang = numBeats > 0 ? ((mAngEnd - mAngStart) * beat / numBeats + mAngStart) : mAngStart;
    return Coord{ RoundToCoordUnits(mOrigin.x + cos(curr_ang) * mRadius), RoundToCoordUnits(mOrigin.y - sin(curr_ang) * mRadius) };
}

auto CommandRotate::FacingDirectionAtBeat(unsigned beat) const -> CalChart::Degree
{
    auto numBeats = NumBeats();
    auto curr_ang = numBeats > 0 ? (mAngEnd - mAngStart) * beat / numBeats + mAngStart : mAngStart;
    if (mAngEnd > mAngStart) {
        return curr_ang + mFace;
    }
    return curr_ang - mFace;
}

auto CommandRotate::GenCC_DrawCommand() const -> Draw::DrawCommand
{
    auto start = (mAngStart < mAngEnd) ? mAngStart : mAngEnd;
    auto end = (mAngStart < mAngEnd) ? mAngEnd : mAngStart;
    auto x_start = static_cast<CalChart::Coord::units>(RoundToCoordUnits(mOrigin.x + cos(start) * mRadius));
    auto y_start = static_cast<CalChart::Coord::units>(RoundToCoordUnits(mOrigin.y - sin(start) * mRadius));
    auto x_end = static_cast<CalChart::Coord::units>(RoundToCoordUnits(mOrigin.x + cos(end) * mRadius));
    auto y_end = static_cast<CalChart::Coord::units>(RoundToCoordUnits(mOrigin.y - sin(end) * mRadius));

    return Draw::Arc{
        { x_start, y_start },
        { x_end, y_end },
        mOrigin
    };
}

auto CommandRotate::toOnlineViewerJSON() const -> nlohmann::json
{
    auto start = PositionAtBeat(0);
    nlohmann::json j;
    j["type"] = "arc";
    j["start_x"] = ToOnlineViewer::xPosition(start.x);
    j["start_y"] = ToOnlineViewer::yPosition(start.y);
    j["center_x"] = ToOnlineViewer::xPosition(mOrigin.x);
    j["center_y"] = ToOnlineViewer::yPosition(mOrigin.y);
    j["angle"] = (-(mAngEnd - mAngStart)).getValue();
    j["beats"] = static_cast<double>(NumBeats());
    j["beats_per_step"] = static_cast<double>(1);
    j["facing_offset"] = (-mFace + CalChart::Degree::East()).getValue();
    return j;
}

namespace {
    template <std::ranges::input_range Range>
        requires(std::is_convertible_v<std::ranges::range_value_t<Range>, CalChart::Animate::Command>)
    auto GetBeatsPerCont(Range&& range)
    {
        return std::views::all(std::forward<Range>(range) | std::views::transform([](auto cmd) { return NumBeats(cmd); }));
    }

    template <std::ranges::input_range Range>
        requires(std::is_convertible_v<std::ranges::range_value_t<Range>, CalChart::Animate::Command>)
    auto GetRunningBeats(Range&& range)
    {
        auto allBeats = CalChart::Ranges::ToVector<Beats>(GetBeatsPerCont(std::forward<Range>(range)));
        auto running = std::vector<Beats>(allBeats.size());
        std::inclusive_scan(allBeats.begin(), allBeats.end(), running.begin());
        return running;
    }

    auto LeadingBeatsAre0(std::vector<Command> const& commands) -> size_t
    {
        return std::distance(
            commands.begin(),
            std::ranges::find_if(commands.begin(), commands.end(), [](auto&& cmd) {
                return NumBeats(cmd) != 0;
            }));
    }

    auto BeatToCommandOffsetAndBeatImpl(
        Beats beat,
        std::vector<Command> const& commands,
        std::vector<Beats> const& runningBeatCount)
        -> std::pair<std::pair<size_t, Beats>, std::pair<size_t, Beats>>
    {
        // count the number of 0s
        auto leadingBeats = static_cast<Beats>(LeadingBeatsAre0(commands));
        if (leadingBeats > 0 && beat == 0) {
            return { { 1, 0 }, { 0, 0 } };
        }
        beat -= leadingBeats;
        auto where = std::ranges::find_if(runningBeatCount, [beat](auto thisBeat) { return beat < thisBeat; });
        auto totalBeats = runningBeatCount.empty() ? Beats{ 0 } : runningBeatCount.back();
        if (where == runningBeatCount.end()) {
            return { { runningBeatCount.size(), beat - totalBeats }, { runningBeatCount.size(), beat - totalBeats } };
        }
        auto index = std::distance(runningBeatCount.begin(), where);
        auto sheetIndex = std::distance(runningBeatCount.begin(), where);
        auto thisBeat = beat - (*where - NumBeats(commands.at(index)));
        // any sort of index makeup, we do here.
        if (thisBeat == 0 && index > 0 && leadingBeats == 0) {
            if (NumBeats(commands.at(index - 1)) == 0) {
                sheetIndex -= 1;
            }
        }

        return { { index, thisBeat }, { sheetIndex, thisBeat } };
    }

    auto ComputeCachedMarcherInfo(
        std::vector<Command> const& commands,
        std::vector<Beats> const& runningBeatCount)
        -> std::vector<MarcherInfo>
    {
        auto totalBeats = runningBeatCount.empty() ? Beats{ 0 } : runningBeatCount.back();
        auto result = std::vector<MarcherInfo>{};
        result.reserve(totalBeats + 1); // +1 for beat 0

        for (Beats beat = 0; beat <= totalBeats; ++beat) {
            auto [position, facing] = BeatToCommandOffsetAndBeatImpl(beat, commands, runningBeatCount);
            auto [which, newBeat] = position;
            auto [whichFacing, newBeatFacing] = facing;

            if (which >= commands.size()) {
                result.emplace_back();
            } else {
                result.emplace_back(
                    PositionAtBeat(commands.at(which), newBeat),
                    CalChart::Radian{ FacingDirectionAtBeat(commands.at(whichFacing), newBeatFacing) },
                    StepStyle(commands.at(which)));
            }
        }

        return result;
    }
}

Commands::Commands(std::vector<Command> const& commands)
    : mCommands(commands)
    , mRunningBeatCount{ GetRunningBeats(commands) }
    , mCachedMarcherInfo{ ComputeCachedMarcherInfo(commands, mRunningBeatCount) }
{
}

auto Commands::TotalBeats() const -> Beats
{
    if (mRunningBeatCount.empty()) {
        return 0;
    }
    return mRunningBeatCount.back();
}

auto Commands::BeatToCommandOffsetAndBeat(Beats beat) const -> std::pair<std::pair<size_t, Beats>, std::pair<size_t, Beats>>
{
    return BeatToCommandOffsetAndBeatImpl(beat, mCommands, mRunningBeatCount);
}

auto Commands::MarcherInfoAtBeat(Beats beat) const -> MarcherInfo
{
    if (beat >= mCachedMarcherInfo.size()) {
        return {};
    }
    return mCachedMarcherInfo[beat];
}

auto Commands::GeneratePathToDraw(Coord::units endRadius) const -> std::vector<Draw::DrawCommand>
{
    auto drawCommands = CalChart::Ranges::ToVector<Draw::DrawCommand>(
        mCommands | std::views::transform([](auto&& cmd) {
            return GenCC_DrawCommand(cmd);
        }));
    auto position = End(mCommands.back());
    // now at this point we should put in a circle for end point
    drawCommands.emplace_back(CalChart::Draw::Circle{ position, endRadius, true });
    return drawCommands;
}

auto Commands::toOnlineViewerJSON() const -> std::vector<nlohmann::json>
{
    return CalChart::Ranges::ToVector<nlohmann::json>(
        mCommands | std::views::transform([](auto&& cmd) { return CalChart::Animate::toOnlineViewerJSON(cmd); }));
}
}
