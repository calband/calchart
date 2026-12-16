/*
 * ui_enums.h
 * Central place for all UI id enumerations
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

#include "CalChartSizes.h"

auto GetBitmapBundle([[maybe_unused]] const char bits[], [[maybe_unused]] int width, [[maybe_unused]] int height,
    [[maybe_unused]] const char svg[]) -> wxBitmapBundle
{
    //  return ScaleButtonBitmap(wxBitmap(bits, width, height));
    return wxBitmapBundle::FromSVG(svg, wxSize(width, height));
}

auto GetBitmap(const char bits[], int width, int height, [[maybe_unused]] const char svg[]) -> wxBitmap
{
    return ScaleButtonBitmap(wxBitmap(bits, width, height));
}

auto GetUnscaledBitmap(const char bits[], int width, int height, [[maybe_unused]] const char svg[]) -> wxBitmap
{
    return wxBitmap(bits, width, height);
}
