#include "RuntimeResources.h"

#include <memory>
#include <wx/filename.h>
#include <wx/log.h>
#include <wx/mstream.h>
#include <wx/stdpaths.h>
#include <wx/wfstream.h>
#include <wx/zipstrm.h>

#ifdef __WXMSW__
#include <windows.h>
#endif

namespace CalChart::RuntimeResources {
namespace {
    wxString temporaryRoot;
}

auto ExtractArchive(wxInputStream& input, wxString const& directory) -> bool
{
    wxZipInputStream archive(input);
    size_t count = 0;
    while (auto entry = std::unique_ptr<wxZipEntry>{ archive.GetNextEntry() }) {
        auto name = entry->GetName(wxPATH_UNIX);
        if (name.empty() || name.StartsWith("/") || name.Contains("\\") || name.Contains(":")) {
            wxLogError("Invalid resource archive path: %s", name);
            return false;
        }
        auto parts = wxSplit(name, '/');
        for (auto const& part : parts) {
            if (part == ".." || part == ".") {
                wxLogError("Invalid resource archive path: %s", name);
                return false;
            }
        }
        auto output = wxFileName(directory + wxFILE_SEP_PATH + name);
        if (entry->IsDir()) {
            if (!wxFileName::Mkdir(output.GetFullPath(), wxS_DIR_DEFAULT, wxPATH_MKDIR_FULL)) {
                return false;
            }
            continue;
        }
        if (!wxFileName::DirExists(output.GetPath())
            && !wxFileName::Mkdir(output.GetPath(), wxS_DIR_DEFAULT, wxPATH_MKDIR_FULL)) {
            return false;
        }
        wxFileOutputStream file(output.GetFullPath());
        if (!file.IsOk()) {
            wxLogError("Could not create resource file: %s", output.GetFullPath());
            return false;
        }
        file.Write(archive);
        if (!file.IsOk() || archive.GetLastError() == wxSTREAM_READ_ERROR
            || (entry->GetSize() != wxInvalidOffset && file.TellO() != entry->GetSize()) || !file.Close()) {
            wxLogError("Could not extract resource file: %s", output.GetFullPath());
            return false;
        }
        ++count;
    }
    if (count == 0 || archive.GetLastError() == wxSTREAM_READ_ERROR) {
        wxLogError("Resource archive is empty or invalid");
        return false;
    }
    return true;
}

auto Initialize() -> bool
{
#ifdef __WXMSW__
    auto resource = FindResourceW(nullptr, MAKEINTRESOURCEW(101), MAKEINTRESOURCEW(10));
    auto loaded = resource ? LoadResource(nullptr, resource) : nullptr;
    auto size = resource ? SizeofResource(nullptr, resource) : 0;
    auto data = loaded ? LockResource(loaded) : nullptr;
    if (!data || size == 0) {
        wxLogError("The embedded CalChart resources could not be loaded.");
        return false;
    }
    temporaryRoot = wxFileName::CreateTempFileName("calchart-resources-");
    if (temporaryRoot.empty() || !wxRemoveFile(temporaryRoot) || !wxMkdir(temporaryRoot)) {
        wxLogError("Could not create a temporary directory for CalChart resources.");
        temporaryRoot.clear();
        return false;
    }
    wxMemoryInputStream stream(data, size);
    if (!ExtractArchive(stream, temporaryRoot)) {
        Cleanup();
        return false;
    }
#endif
    return true;
}

void Cleanup()
{
    if (!temporaryRoot.empty()) {
        if (!wxFileName::Rmdir(temporaryRoot, wxPATH_RMDIR_RECURSIVE)) {
            wxLogWarning("Could not remove temporary resource directory: %s", temporaryRoot);
        }
        temporaryRoot.clear();
    }
}

auto Root() -> wxString
{
#ifdef __WXMSW__
    return temporaryRoot;
#elif defined(__APPLE__) && (__APPLE__)
    return wxStandardPaths::Get().GetResourcesDir();
#else
    return wxFileName(wxStandardPaths::Get().GetExecutablePath()).GetPath();
#endif
}

auto Common() -> wxString
{
#if defined(__APPLE__) && (__APPLE__)
    return Root();
#else
    return Root() + wxFILE_SEP_PATH + "resources";
#endif
}

}
