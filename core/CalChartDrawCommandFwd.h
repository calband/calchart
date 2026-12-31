#pragma once
/*
 * CalChartDrawCommandFwd.h
 * Names of the draw command types, for headers that only declare functions using them.
 */

/*
   Copyright (C) 1995-2024  Garrick Brian Meeker, Richard Michael Powell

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

// Include CalChartDrawCommand.h instead if you need to create, inspect, or store draw commands.

#include <variant>

namespace CalChart::Draw {
struct OpaqueImageData;

// items
struct Ignore;
struct Line;
struct Arc;
struct Ellipse;
struct Circle;
struct Rectangle;
struct Text;
struct Image;
struct Tab;
using DrawItems = std::variant<Ignore, Line, Arc, Ellipse, Circle, Rectangle, Text, Image, Tab>;

// meta manipulators
// This is the way that we specify the color/font for all the descent commands.
struct OverrideFont;
struct OverrideTextForeground;
struct OverrideBrush;
struct OverridePen;
struct OverrideBrushAndPen;
using DrawManipulators
    = std::variant<OverrideFont, OverrideTextForeground, OverrideBrush, OverridePen, OverrideBrushAndPen>;

// These are the way we can specify how to lay out images.
struct VStack;
struct HStack;
struct ZStack;
using DrawStack = std::variant<VStack, HStack, ZStack>;

using DrawCommand = std::variant<Draw::DrawItems, Draw::DrawManipulators, Draw::DrawStack>;
}
