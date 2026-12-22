#pragma once

#include <wx/string.h>

class wxInputStream;

namespace CalChart::RuntimeResources {

// Extracts into an existing, empty directory.
auto ExtractArchive(wxInputStream& input, wxString const& directory) -> bool;
auto Initialize() -> bool;
void Cleanup();
auto Root() -> wxString;
auto Common() -> wxString;

}
