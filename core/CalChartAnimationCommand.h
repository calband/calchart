#pragma once
/*
 * CalChartAnimationCommand.h
 * Classes for the Animation Commands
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

#include "CalChartAngles.h"
#include "CalChartAnimationTypes.h"
#include "CalChartCoord.h"
#include "CalChartDrawCommandFwd.h"
#include "CalChartTypes.h"
#include <nlohmann/json_fwd.hpp>

/**
 * Animate::Command
 * With each part of a continuity we want to be able to determine the following:
 * Where the Marcher's position is at distinct points (Start, End, or any Beat)
 * Which direction they are moving/marching.
 * How many beats is that particular continuity.
 * What step type they are doing.
 *
 * Continuities can be broken down into 3 distinct types:
 *  Still: Marcher not moving, but facing a direction and having a step type
 *  Moving: A vector along which to be moving (indicating how far to move each point) and where to face
 *  Rotate: A point which to rotate, radius, start and end angles
 *
 * Animate::Command is a variant that is one of these objects.
 * We use variant here to have a way to treat these objects like values.
 */

namespace CalChart::Animate {

class CommandStill;
class CommandMove;
class CommandRotate;
using Command = std::variant<CommandStill, CommandMove, CommandRotate>;

struct MarcherInfo {
    CalChart::Coord mPosition{};
    CalChart::Radian mFacingDirection{};
    CalChart::MarchingStyle mStepStyle = CalChart::MarchingStyle::HighStep;
    friend auto operator==(MarcherInfo const& lhs, MarcherInfo const& rhs) -> bool
    {
        return lhs.mPosition == rhs.mPosition && lhs.mFacingDirection.IsEqual(rhs.mFacingDirection) && lhs.mStepStyle == rhs.mStepStyle;
    };
};

class CommandStill {
public:
    enum class Style {
        MarkTime,
        StandAndPlay,
        Close,
    };
    CommandStill(Coord start, Beats beats, Style style, CalChart::Degree direction)
        : mStart{ start }
        , mNumBeats{ beats }
        , mDirection{ direction }
        , mStyle{ style }
    {
    }

    [[nodiscard]] auto WithBeats(Beats beats) const -> CommandStill
    {
        return CommandStill{ mStart, beats, mStyle, mDirection };
    }

    [[nodiscard]] auto End() const -> Coord { return mStart; }
    [[nodiscard]] auto PositionAtBeat([[maybe_unused]] Beats beat) const -> Coord { return mStart; }
    [[nodiscard]] auto FacingDirectionAtBeat([[maybe_unused]] Beats beat) const { return mDirection; }
    [[nodiscard]] auto MotionDirectionAtBeat([[maybe_unused]] Beats beat) const { return mDirection; }

    [[nodiscard]] auto NumBeats() const -> Beats { return mNumBeats; }
    [[nodiscard]] auto StepStyle() const -> MarchingStyle
    {
        return mStyle == Style::MarkTime ? MarchingStyle::HighStep : MarchingStyle::Close;
    }

    [[nodiscard]] auto GenCC_DrawCommand() const -> Draw::DrawCommand;
    [[nodiscard]] auto toOnlineViewerJSON() const -> nlohmann::json;

    friend auto operator==(CommandStill const&, CommandStill const&) -> bool = default;

private:
    Coord mStart;
    Beats mNumBeats;
    CalChart::Degree mDirection;
    Style mStyle = Style::MarkTime;
};

class CommandMove {
public:
    CommandMove(Coord start, Beats beats, Coord movement)
        : CommandMove{ start, beats, movement, CalChart::Degree{ movement.Direction() } }
    {
    }
    CommandMove(Coord start, Beats beats, Coord movement, CalChart::Degree direction)
        : mStart{ start }
        , mNumBeats{ beats }
        , mMovement{ movement }
        , mDirection{ direction }
    {
    }

    [[nodiscard]] auto WithBeats(Beats beats) const -> CommandMove
    {
        return CommandMove{ mStart, beats, mMovement, mDirection };
    }

    [[nodiscard]] auto End() const -> Coord { return mStart + mMovement; }

    [[nodiscard]] auto PositionAtBeat(Beats beat) const -> Coord;
    [[nodiscard]] auto FacingDirectionAtBeat([[maybe_unused]] Beats beat) const
    {
        //        std::cout << "Asking for move facing at beat " << beat << " dir " << mDirection << " in radian: " << CalChart::Radian{ mDirection } << "\n";
        return mDirection;
    }
    [[nodiscard]] auto MotionDirectionAtBeat([[maybe_unused]] Beats beat) const { return CalChart::Degree{ mMovement.Direction() }; }

    [[nodiscard]] auto NumBeats() const -> Beats { return mNumBeats; }
    [[nodiscard]] auto StepStyle() const -> MarchingStyle { return MarchingStyle::HighStep; }

    [[nodiscard]] auto GenCC_DrawCommand() const -> Draw::DrawCommand;
    [[nodiscard]] auto toOnlineViewerJSON() const -> nlohmann::json;

    friend auto operator==(CommandMove const&, CommandMove const&) -> bool = default;

private:
    Coord mStart;
    Beats mNumBeats;
    Coord mMovement;
    CalChart::Degree mDirection;
};

class CommandRotate {
public:
    CommandRotate(
        Beats beats,
        Coord cntr,
        double radius,
        CalChart::Degree ang1,
        CalChart::Degree ang2,
        bool backwards = false);
    CommandRotate(
        Coord start,
        Beats beats,
        Coord cntr,
        double radius,
        CalChart::Degree ang1,
        CalChart::Degree ang2,
        CalChart::Degree face)
        : mStart{ start }
        , mNumBeats{ beats }
        , mOrigin{ cntr }
        , mRadius{ radius }
        , mAngStart{ ang1 }
        , mAngEnd{ ang2 }
        , mFace{ face }
    {
    }

    [[nodiscard]] auto WithBeats(Beats beats) const -> CommandRotate
    {
        return CommandRotate{ mStart, beats, mOrigin, mRadius, mAngStart, mAngEnd, mFace };
    }

    [[nodiscard]] auto End() const -> Coord;
    [[nodiscard]] auto PositionAtBeat([[maybe_unused]] Beats beat) const -> Coord;
    [[nodiscard]] auto FacingDirectionAtBeat(Beats beat) const -> CalChart::Degree;
    [[nodiscard]] auto MotionDirectionAtBeat(Beats beat) const { return FacingDirectionAtBeat(beat); }

    [[nodiscard]] auto NumBeats() const -> Beats { return mNumBeats; }
    [[nodiscard]] auto StepStyle() const -> MarchingStyle { return MarchingStyle::HighStep; }

    [[nodiscard]] auto GenCC_DrawCommand() const -> Draw::DrawCommand;
    [[nodiscard]] auto toOnlineViewerJSON() const -> nlohmann::json;

    friend auto operator==(CommandRotate const&, CommandRotate const&) -> bool = default;

private:
    Coord mStart;
    Beats mNumBeats;
    Coord mOrigin;
    double mRadius;
    CalChart::Degree mAngStart;
    CalChart::Degree mAngEnd;
    CalChart::Degree mFace;
};

using Command = std::variant<CommandStill, CommandMove, CommandRotate>;

auto End(Command const& cmd) -> Coord;
auto PositionAtBeat(Command const& cmd, Beats beats) -> Coord;
auto FacingDirectionAtBeat(Command const& cmd, Beats beats) -> CalChart::Degree;
auto MotionDirectionAtBeat(Command const& cmd, Beats beats) -> CalChart::Degree;
auto NumBeats(Command const& cmd) -> Beats;
auto StepStyle(Command const& cmd) -> MarchingStyle;
auto GenCC_DrawCommand(Command const& cmd) -> Draw::DrawCommand;
auto toOnlineViewerJSON(Command const& cmd) -> nlohmann::json;

auto WithBeats(Command const& cmd, Beats beats) -> Command;

class Commands {
public:
    explicit Commands(std::vector<Command> const& commands);
    [[nodiscard]] auto TotalBeats() const -> Beats;
    // which command, beat for position/step and which command,beat for facing
    [[nodiscard]] auto BeatToCommandOffsetAndBeat(Beats beat) const -> std::pair<std::pair<size_t, Beats>, std::pair<size_t, Beats>>;
    [[nodiscard]] auto MarcherInfoAtBeat(Beats beat) const -> MarcherInfo;
    [[nodiscard]] auto GeneratePathToDraw(Coord::units endRadius) const -> std::vector<Draw::DrawCommand>;
    [[nodiscard]] auto toOnlineViewerJSON() const -> std::vector<nlohmann::json>;

private:
    std::vector<Command> mCommands;
    std::vector<Beats> mRunningBeatCount;
    std::vector<MarcherInfo> const mCachedMarcherInfo;
};

}
