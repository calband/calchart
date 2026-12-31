/*
 * CalChartFileFormat.cpp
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

#include "CalChartFileFormat.h"
#include <format>

namespace CalChart {

void ThrowNotEnoughData(std::string_view what, std::size_t need, std::size_t have)
{
    throw std::runtime_error(std::format("not enough data for {}.  Need {}, currently have {}", what, need, have));
}

}
