/*
 * CC_DrawCommand.h
 * Class for how to draw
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

#include "CalChartDrawCommand.h"
#include "CalChartCoord.h"
#include "CalChartPoint.h"
#include <vector>

namespace CalChart::Draw {

auto operator==(OverrideFont const& lhs, OverrideFont const& rhs) -> bool
{
    return lhs.font == rhs.font && lhs.commands == rhs.commands;
}
auto operator==(OverrideTextForeground const& lhs, OverrideTextForeground const& rhs) -> bool
{
    return lhs.brushAndPen == rhs.brushAndPen && lhs.commands == rhs.commands;
}
auto operator==(OverrideBrush const& lhs, OverrideBrush const& rhs) -> bool
{
    return lhs.brush == rhs.brush && lhs.commands == rhs.commands;
}
auto operator==(OverridePen const& lhs, OverridePen const& rhs) -> bool
{
    return lhs.pen == rhs.pen && lhs.commands == rhs.commands;
}
auto operator==(OverrideBrushAndPen const& lhs, OverrideBrushAndPen const& rhs) -> bool
{
    return lhs.brushAndPen == rhs.brushAndPen && lhs.commands == rhs.commands;
}

auto operator==(VStack const& lhs, VStack const& rhs) -> bool
{
    return lhs.commands == rhs.commands && lhs.align == rhs.align;
}
auto operator==(HStack const& lhs, HStack const& rhs) -> bool
{
    return lhs.commands == rhs.commands && lhs.align == rhs.align;
}
auto operator==(ZStack const& lhs, ZStack const& rhs) -> bool
{
    return lhs.commands == rhs.commands && lhs.align == rhs.align;
}

#define IMPLEMENT_ADD_SUB_OPERATORS(WHICH)                                                                             \
    auto operator+(WHICH const& lhs, Coord rhs)->WHICH                                                                 \
    {                                                                                                                  \
        return std::visit(                                                                                             \
            overloaded{                                                                                                \
                [rhs](auto arg) { return WHICH{ arg + rhs }; },                                                        \
            },                                                                                                         \
            lhs);                                                                                                      \
    }                                                                                                                  \
    auto operator+(Coord lhs, WHICH const& rhs)->WHICH                                                                 \
    {                                                                                                                  \
        return std::visit(                                                                                             \
            overloaded{                                                                                                \
                [lhs](auto arg) { return WHICH{ lhs + arg }; },                                                        \
            },                                                                                                         \
            rhs);                                                                                                      \
    }                                                                                                                  \
    auto operator-(WHICH const& lhs, Coord rhs)->WHICH                                                                 \
    {                                                                                                                  \
        return std::visit(                                                                                             \
            overloaded{                                                                                                \
                [rhs](auto arg) { return WHICH{ arg - rhs }; },                                                        \
            },                                                                                                         \
            lhs);                                                                                                      \
    }                                                                                                                  \
    auto operator-(Coord lhs, WHICH const& rhs)->WHICH                                                                 \
    {                                                                                                                  \
        return std::visit(                                                                                             \
            overloaded{                                                                                                \
                [lhs](auto arg) { return WHICH{ lhs - arg }; },                                                        \
            },                                                                                                         \
            rhs);                                                                                                      \
    }

IMPLEMENT_ADD_SUB_OPERATORS(DrawItems);
IMPLEMENT_ADD_SUB_OPERATORS(DrawManipulators);
IMPLEMENT_ADD_SUB_OPERATORS(DrawStack);
IMPLEMENT_ADD_SUB_OPERATORS(DrawCommand);

#undef IMPLEMENT_ADD_SUB_OPERATORS

auto operator+(OverrideFont const& lhs, Coord rhs) -> OverrideFont
{
    return OverrideFont{ lhs.font, lhs.commands + rhs };
}
auto operator+(Coord lhs, OverrideFont const& rhs) -> OverrideFont
{
    return OverrideFont{ rhs.font, lhs + rhs.commands };
}
auto operator-(OverrideFont const& lhs, Coord rhs) -> OverrideFont
{
    return OverrideFont{ lhs.font, lhs.commands - rhs };
}
auto operator-(Coord lhs, OverrideFont const& rhs) -> OverrideFont
{
    return OverrideFont{ rhs.font, lhs - rhs.commands };
}
auto operator+(OverrideBrush const& lhs, Coord rhs) -> OverrideBrush
{
    return OverrideBrush{ lhs.brush, lhs.commands + rhs };
}
auto operator+(Coord lhs, OverrideBrush const& rhs) -> OverrideBrush
{
    return OverrideBrush{ rhs.brush, lhs + rhs.commands };
}
auto operator-(OverrideBrush const& lhs, Coord rhs) -> OverrideBrush
{
    return OverrideBrush{ lhs.brush, lhs.commands - rhs };
}
auto operator-(Coord lhs, OverrideBrush const& rhs) -> OverrideBrush
{
    return OverrideBrush{ rhs.brush, lhs - rhs.commands };
}
auto operator+(OverridePen const& lhs, Coord rhs) -> OverridePen { return OverridePen{ lhs.pen, lhs.commands + rhs }; }
auto operator+(Coord lhs, OverridePen const& rhs) -> OverridePen { return OverridePen{ rhs.pen, lhs + rhs.commands }; }
auto operator-(OverridePen const& lhs, Coord rhs) -> OverridePen { return OverridePen{ lhs.pen, lhs.commands - rhs }; }
auto operator-(Coord lhs, OverridePen const& rhs) -> OverridePen { return OverridePen{ rhs.pen, lhs - rhs.commands }; }
auto operator+(OverrideBrushAndPen const& lhs, Coord rhs) -> OverrideBrushAndPen
{
    return OverrideBrushAndPen{ lhs.brushAndPen, lhs.commands + rhs };
}
auto operator+(Coord lhs, OverrideBrushAndPen const& rhs) -> OverrideBrushAndPen
{
    return OverrideBrushAndPen{ rhs.brushAndPen, lhs + rhs.commands };
}
auto operator-(OverrideBrushAndPen const& lhs, Coord rhs) -> OverrideBrushAndPen
{
    return OverrideBrushAndPen{ lhs.brushAndPen, lhs.commands - rhs };
}
auto operator-(Coord lhs, OverrideBrushAndPen const& rhs) -> OverrideBrushAndPen
{
    return OverrideBrushAndPen{ rhs.brushAndPen, lhs - rhs.commands };
}
auto operator+(OverrideTextForeground const& lhs, Coord rhs) -> OverrideTextForeground
{
    return OverrideTextForeground{ lhs.brushAndPen, lhs.commands + rhs };
}
auto operator+(Coord lhs, OverrideTextForeground const& rhs) -> OverrideTextForeground
{
    return OverrideTextForeground{ rhs.brushAndPen, lhs + rhs.commands };
}
auto operator-(OverrideTextForeground const& lhs, Coord rhs) -> OverrideTextForeground
{
    return OverrideTextForeground{ lhs.brushAndPen, lhs.commands - rhs };
}
auto operator-(Coord lhs, OverrideTextForeground const& rhs) -> OverrideTextForeground
{
    return OverrideTextForeground{ rhs.brushAndPen, lhs - rhs.commands };
}

auto operator+(VStack const& lhs, Coord rhs) -> VStack { return VStack{ lhs.commands, lhs.align, lhs.offset + rhs }; }
auto operator+(Coord lhs, VStack const& rhs) -> VStack { return VStack{ rhs.commands, rhs.align, lhs + rhs.offset }; }
auto operator-(VStack const& lhs, Coord rhs) -> VStack { return VStack{ lhs.commands, lhs.align, lhs.offset - rhs }; }
auto operator-(Coord lhs, VStack const& rhs) -> VStack { return VStack{ rhs.commands, rhs.align, lhs - rhs.offset }; }
auto operator+(HStack const& lhs, Coord rhs) -> HStack { return HStack{ lhs.commands, lhs.align, lhs.offset + rhs }; }
auto operator+(Coord lhs, HStack const& rhs) -> HStack { return HStack{ rhs.commands, rhs.align, lhs + rhs.offset }; }
auto operator-(HStack const& lhs, Coord rhs) -> HStack { return HStack{ lhs.commands, lhs.align, lhs.offset - rhs }; }
auto operator-(Coord lhs, HStack const& rhs) -> HStack { return HStack{ rhs.commands, rhs.align, lhs - rhs.offset }; }
auto operator+(ZStack const& lhs, Coord rhs) -> ZStack { return ZStack{ lhs.commands, lhs.align, lhs.offset + rhs }; }
auto operator+(Coord lhs, ZStack const& rhs) -> ZStack { return ZStack{ rhs.commands, rhs.align, lhs + rhs.offset }; }
auto operator-(ZStack const& lhs, Coord rhs) -> ZStack { return ZStack{ lhs.commands, lhs.align, lhs.offset - rhs }; }
auto operator-(Coord lhs, ZStack const& rhs) -> ZStack { return ZStack{ rhs.commands, rhs.align, lhs - rhs.offset }; }

auto withFont(Font font, DrawCommand command) -> DrawCommand
{
    return withFont(font, std::vector<DrawCommand>{ std::move(command) });
}
auto withBrush(Brush brush, DrawCommand command) -> DrawCommand
{
    return withBrush(brush, std::vector<DrawCommand>{ std::move(command) });
}
auto withPen(Pen pen, DrawCommand command) -> DrawCommand
{
    return withPen(pen, std::vector<DrawCommand>{ std::move(command) });
}
auto withBrushAndPen(BrushAndPen brushAndPen, DrawCommand command) -> DrawCommand
{
    return withBrushAndPen(brushAndPen, std::vector<DrawCommand>{ std::move(command) });
}
auto withTextForeground(BrushAndPen brushAndPen, DrawCommand command) -> DrawCommand
{
    return withTextForeground(brushAndPen, std::vector<DrawCommand>{ std::move(command) });
}

auto toCenterText(std::string text) -> DrawCommand
{
    return Text{ {}, std::move(text), Text::TextAnchor::HorizontalCenter | Text::TextAnchor::Top };
}

namespace Field {
    // Construct commands for the field outline
    auto CreateOutline(Coord const& fieldsize) -> std::vector<DrawCommand>
    {
        return std::vector<DrawCommand>{
            Line{ CalChart::Coord(0, 0), CalChart::Coord(fieldsize.x, 0) },
            Line{ CalChart::Coord(fieldsize.x, 0), CalChart::Coord(fieldsize.x, fieldsize.y) },
            Line{ CalChart::Coord(fieldsize.x, fieldsize.y), CalChart::Coord(0, fieldsize.y) },
            Line{ CalChart::Coord(0, fieldsize.y), CalChart::Coord(0, 0) },
        };
    }

    // Construct commands for the vertical solid line down from the top
    auto CreateVerticalSolidLine(CalChart::Coord const& fieldsize, int step1) -> std::vector<DrawCommand>
    {
        auto step8 = 8 * step1;
        std::vector<DrawCommand> result;
        for (auto j = 0; j <= fieldsize.x; j += step8) {
            result.emplace_back(Line{ CalChart::Coord(j, 0), CalChart::Coord(j, fieldsize.y) });
        }
        return result;
    }

    // Construct commands for the vertical solid line down from the top
    auto CreateVerticalDottedLine(CalChart::Coord const& fieldsize, int step1) -> std::vector<DrawCommand>
    {
        auto step2 = 2 * step1;
        auto step4 = 4 * step1;
        auto step8 = 8 * step1;
        std::vector<DrawCommand> result;
        for (auto j = step4; j < fieldsize.x; j += step8) {
            // draw mid-dotted lines
            for (auto k = 0; k < fieldsize.y; k += step2) {
                result.emplace_back(Line{ CalChart::Coord(j, k), CalChart::Coord(j, k + step1) });
            }
        }
        return result;
    }

    auto CreateHorizontalDottedLine(CalChart::Coord const& fieldsize, int mode_HashW, int mode_HashE, int step1) -> std::vector<DrawCommand>
    {
        auto step2 = 2 * step1;
        auto step4 = 4 * step1;
        std::vector<DrawCommand> result;
        for (auto j = step4; j < fieldsize.y; j += step4) {
            if ((j == CalChart::Int2CoordUnits(mode_HashW)) || j == CalChart::Int2CoordUnits(mode_HashE))
                continue;
            for (auto k = 0; k < fieldsize.x; k += step2) {
                result.emplace_back(Line{ CalChart::Coord(k, j), CalChart::Coord(k + step1, j) });
            }
        }
        return result;
    }

    // Draw the hashes
    auto CreateHashes(CalChart::Coord const& fieldsize, int mode_HashW, int mode_HashE, int step1) -> std::vector<DrawCommand>
    {
        auto step8 = 8 * step1;
        std::vector<DrawCommand> result;
        auto hashW = CalChart::Int2CoordUnits(mode_HashW);
        auto hashE = CalChart::Int2CoordUnits(mode_HashE);
        for (auto j = CalChart::Int2CoordUnits(0); j < fieldsize.x; j += step8) {
            result.emplace_back(Line{
                CalChart::Coord(j + CalChart::Float2CoordUnits(0.0 * 8), hashW),
                CalChart::Coord(j + CalChart::Float2CoordUnits(0.1 * 8), hashW) });
            result.emplace_back(Line{
                CalChart::Coord(j + CalChart::Float2CoordUnits(0.9 * 8), hashW),
                CalChart::Coord(j + CalChart::Float2CoordUnits(1.0 * 8), hashW) });

            result.emplace_back(Line{
                CalChart::Coord(j + CalChart::Float2CoordUnits(0.0 * 8), hashE),
                CalChart::Coord(j + CalChart::Float2CoordUnits(0.1 * 8), hashE) });
            result.emplace_back(Line{
                CalChart::Coord(j + CalChart::Float2CoordUnits(0.9 * 8), hashE),
                CalChart::Coord(j + CalChart::Float2CoordUnits(1.0 * 8), hashE) });
        }
        return result;
    }

    // Draw the hashes
    auto CreateHashTicks(CalChart::Coord const& fieldsize, int mode_HashW, int mode_HashE, int step1) -> std::vector<DrawCommand>
    {
        auto step8 = 8 * step1;
        std::vector<DrawCommand> result;
        auto hashW = CalChart::Int2CoordUnits(mode_HashW);
        auto hashE = CalChart::Int2CoordUnits(mode_HashE);
        for (auto j = CalChart::Int2CoordUnits(0); j < fieldsize.x; j += step8) {
            for (size_t midhash = 1; midhash < 5; ++midhash) {
                result.emplace_back(Line{
                    CalChart::Coord(j + CalChart::Float2CoordUnits(midhash / 5.0 * 8), hashW),
                    CalChart::Coord(j + CalChart::Float2CoordUnits(midhash / 5.0 * 8), CalChart::Float2CoordUnits(mode_HashW - (0.2 * 8))) });
                result.emplace_back(Line{
                    CalChart::Coord(j + CalChart::Float2CoordUnits(midhash / 5.0 * 8), hashE),
                    CalChart::Coord(j + CalChart::Float2CoordUnits(midhash / 5.0 * 8), CalChart::Float2CoordUnits(mode_HashE + (0.2 * 8))) });
            }
        }
        return result;
    }

    auto CreateYardlineLabels(std::vector<std::string> const& yard_text, CalChart::Coord const& fieldsize, int offset, int step1) -> std::vector<DrawCommand>
    {
        auto step8 = 8 * step1;
        std::vector<DrawCommand> result;
        for (int i = 0; i < CalChart::CoordUnits2Int(fieldsize.x) / 8 + 1; i++) {
            auto text = yard_text[i];

            using TextAnchor = Text::TextAnchor;
            result.emplace_back(Text{ CalChart::Coord(i * step8, offset), text, TextAnchor::Bottom | TextAnchor::HorizontalCenter | TextAnchor::ScreenTop, true });
            result.emplace_back(Text{ CalChart::Coord(i * step8, fieldsize.y - offset), text, TextAnchor::Top | TextAnchor::HorizontalCenter, true });
        }
        return result;
    }

}

}
