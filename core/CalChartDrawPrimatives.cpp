/*
 * CalChartDrawPrimatives.cpp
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

#include "CalChartDrawPrimatives.h"
#include <regex>

namespace CalChart {

auto Color::ToString() const -> std::string
{
    return std::visit(CalChart::overloaded{
                          [](ColorRGB const& color) { return color.ToString(); },
                          [](auto&& color) { return color; },
                      },
        mColor);
}

auto operator<<(std::ostream& os, Color const& color) -> std::ostream&
{
    return std::visit([&os](auto&& v) -> std::ostream& { return os << v; }, color.mColor);
}

auto Color::FromString(std::string const& color) -> Color
{
    auto colorRegex = std::regex{ "\\{(\\d+),(\\d+),(\\d+),(\\d+)\\}" };
    auto colorMatch = std::smatch{};
    if (std::regex_match(color, colorMatch, colorRegex)) {
        auto r = std::stoi(colorMatch[1]);
        auto g = std::stoi(colorMatch[2]);
        auto b = std::stoi(colorMatch[3]);
        return Color(r, g, b);
    }
    return Color{ color };
}

}
