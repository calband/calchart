#include "HelpManager.hpp"
#include "RuntimeResources.h"

#include <wx/msw/wrapwin.h>

#include <iostream>
#include <wx/filename.h>
#include <wx/init.h>
#include <wx/mstream.h>

int wmain(int argc, wchar_t** argv)
{
    wxInitializer initializer;
    if (!initializer || argc != 2) {
        std::cerr << "Could not initialize wxWidgets or missing executable path\n";
        return 1;
    }

    auto module = LoadLibraryExW(argv[1], nullptr, LOAD_LIBRARY_AS_DATAFILE);
    auto resource = module ? FindResourceW(module, MAKEINTRESOURCEW(101), MAKEINTRESOURCEW(10)) : nullptr;
    auto loaded = resource ? LoadResource(module, resource) : nullptr;
    auto size = resource ? SizeofResource(module, resource) : 0;
    auto data = loaded ? LockResource(loaded) : nullptr;
    if (!data || size == 0) {
        std::cerr << "The relocated executable has no embedded resource archive\n";
        if (module) {
            FreeLibrary(module);
        }
        return 1;
    }

    auto root = wxFileName::CreateTempFileName("calchart-test-");
    if (root.empty() || !wxRemoveFile(root) || !wxMkdir(root)) {
        std::cerr << "Could not create test directory\n";
        FreeLibrary(module);
        return 1;
    }
    // Exercise paths containing non-ASCII characters, as found in Windows user profiles.
    auto directory = root + wxFILE_SEP_PATH + wxString::FromUTF8("ressources-\xc3\xa9");
    bool ok = wxMkdir(directory);
    if (ok) {
        wxMemoryInputStream input(data, size);
        ok = CalChart::RuntimeResources::ExtractArchive(input, directory);
    }
    FreeLibrary(module);

    for (auto file : { "resources/calchart.png", "resources/default_sprite_strip.png", "resources/tb_line.svg",
             "resources/show_schema_v1.json", "resources/f0.tga", "docs/html/index.html", "viewer/index.html",
             "viewer/build/css/app.css", "viewer/build/css/graph.css", "viewer/build/js/application.js",
             "viewer/js/vendor/jquery-1.11.1.min.js", "viewer/img/favicon.png" }) {
        if (!wxFileName::FileExists(directory + wxFILE_SEP_PATH + file)) {
            std::cerr << "Missing extracted resource: " << file << '\n';
            ok = false;
        }
    }
    HelpManager help;
    if (!help.LoadHelpHtmlDirectory((directory + "/docs/html").utf8_string()) || !help.HasTopic("index")) {
        std::cerr << "Could not load extracted help\n";
        ok = false;
    } else {
        auto indexPath = wxString::FromUTF8(help.GetHelpTopicPath("index"));
        if (!indexPath.Contains(wxString::FromUTF8("ressources-\xc3\xa9")) || !wxFileName::FileExists(indexPath)) {
            std::cerr << "Extracted help path did not retain Unicode characters\n";
            ok = false;
        }
    }
    if (!wxFileName::Rmdir(root, wxPATH_RMDIR_RECURSIVE)) {
        std::cerr << "Could not remove test directory\n";
        ok = false;
    }
    return ok ? 0 : 1;
}
