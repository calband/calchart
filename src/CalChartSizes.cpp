/*
 * CalChartSizes.cpp
 * Implementation of CalChartSizes functions
 */

/*
   Copyright (C) 1995-2026  Garrick Brian Meeker, Richard Michael Powell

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
#include "basic_ui.h"

auto GetBitmapBundle(std::string_view svg) -> wxBitmapBundle
{
    auto resource = ResolveResourcePath(wxString{ svg });
    return wxBitmapBundle::FromSVGFile(resource, GetDefaultBitmapButtonSize());
}

auto GetBitmap(std::string_view svg) -> wxBitmap
{
    auto resource = ResolveResourcePath(wxString{ svg });
    return wxBitmapBundle::FromSVGFile(resource, GetDefaultBitmapButtonSize()).GetBitmap(GetDefaultBitmapButtonSize());
}

auto GetUnscaledBitmap(const char bits[], int width, int height) -> wxBitmap { return wxBitmap(bits, width, height); }
