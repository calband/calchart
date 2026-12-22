#include "RuntimeResources.h"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <string_view>
#include <vector>
#include <wx/filename.h>
#include <wx/log.h>
#include <wx/mstream.h>
#include <wx/wfstream.h>
#include <wx/zipstrm.h>

namespace {
class TempDirectory {
public:
    TempDirectory()
        : path(wxFileName::CreateTempFileName("calchart-resource-test-"))
    {
        if (path.empty() || !wxRemoveFile(path) || !wxMkdir(path)) {
            throw std::runtime_error("Could not create temporary directory");
        }
    }
    ~TempDirectory() { wxFileName::Rmdir(path, wxPATH_RMDIR_RECURSIVE); }
    wxString path;
};

auto MakeArchive(wxString const& name, int level = 6) -> std::vector<char>
{
    wxMemoryOutputStream buffer;
    {
        wxZipOutputStream archive(buffer);
        archive.SetLevel(level);
        archive.PutNextEntry(name);
        archive.Write("content", 7);
        archive.Close();
    }
    std::vector<char> result(buffer.GetSize());
    buffer.CopyTo(result.data(), result.size());
    return result;
}
}

TEST_CASE("Runtime resources extract nested files", "[resources]")
{
    auto directory = TempDirectory{};
    auto data = MakeArchive("docs/html/index.html");
    wxMemoryInputStream input(data.data(), data.size());
    REQUIRE(CalChart::RuntimeResources::ExtractArchive(input, directory.path));
    wxFileInputStream file(directory.path + "/docs/html/index.html");
    REQUIRE(file.IsOk());
    char content[7]{};
    file.Read(content, sizeof(content));
    CHECK(std::string(content, sizeof(content)) == "content");
}

TEST_CASE("Runtime resources reject invalid archives and unsafe paths", "[resources]")
{
    auto directory = TempDirectory{};
    wxLogNull suppressExpectedErrors;
    SECTION("empty archive")
    {
        char data[] = "not a zip";
        wxMemoryInputStream input(data, sizeof(data));
        CHECK_FALSE(CalChart::RuntimeResources::ExtractArchive(input, directory.path));
    }
    SECTION("parent traversal")
    {
        auto data = MakeArchive("../outside.txt");
        wxMemoryInputStream input(data.data(), data.size());
        CHECK_FALSE(CalChart::RuntimeResources::ExtractArchive(input, directory.path));
    }
    SECTION("backslash parent traversal")
    {
        auto data = MakeArchive("..\\outside.txt");
        wxMemoryInputStream input(data.data(), data.size());
        CHECK_FALSE(CalChart::RuntimeResources::ExtractArchive(input, directory.path));
    }
    SECTION("corrupted file data")
    {
        auto data = MakeArchive("test.txt", 0);
        auto expected = std::string_view{ "content" };
        auto content = std::search(data.begin(), data.end(), expected.begin(), expected.end());
        REQUIRE(content != data.end());
        *content = 'X';
        wxMemoryInputStream input(data.data(), data.size());
        CHECK_FALSE(CalChart::RuntimeResources::ExtractArchive(input, directory.path));
    }
}
