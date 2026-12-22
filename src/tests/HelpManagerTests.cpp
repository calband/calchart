#include "HelpManager.hpp"
#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <fstream>
#include <wx/filename.h>
#include <wx/log.h>

#ifndef _WIN32
#include <unistd.h>
#endif

namespace {

class HelpDirectory {
public:
    explicit HelpDirectory(wxString const& prefix = "calchart-help-test")
    {
        auto temporaryFile = wxFileName::CreateTempFileName(prefix);
        if (temporaryFile.empty() || !wxRemoveFile(temporaryFile) || !wxMkdir(temporaryFile)) {
            throw std::runtime_error("Could not create temporary help directory");
        }
        path = temporaryFile.ToStdString(wxConvUTF8);
    }

    ~HelpDirectory()
    {
        std::error_code error;
        std::filesystem::permissions(path / "unreadable.html", std::filesystem::perms::owner_all, error);
        std::filesystem::permissions(path / "unreadable", std::filesystem::perms::owner_all, error);
        std::filesystem::remove(path / "unreadable.html", error);
        std::filesystem::remove(path / "unreadable", error);
        std::filesystem::remove(path / "index.html", error);
        std::filesystem::remove(path, error);
    }

    void Write(const char* name, const char* content) const
    {
        auto file = std::ofstream(path / name);
        file << content;
        if (!file) {
            throw std::runtime_error("Could not write temporary help file");
        }
    }

    std::filesystem::path path;
};

}

TEST_CASE("HelpManager loads HTML files", "[help]")
{
    auto directory = HelpDirectory{};
    directory.Write("index.html", "<html>Help index</html>");
    auto manager = HelpManager{};
    wxLogNull suppressTestLogging;

    REQUIRE(manager.LoadHelpHtmlDirectory(directory.path.string()));
    CHECK(manager.HasTopic("index"));
    CHECK(manager.GetIndexAsHtml() == "<html>Help index</html>");
    CHECK(manager.GetHelpTopicPath("index") == (directory.path / "index.html").string());
}

TEST_CASE("HelpManager reports a missing help directory", "[help]")
{
    auto directory = HelpDirectory{};
    auto manager = HelpManager{};
    wxLogNull suppressExpectedWarning;

    CHECK_FALSE(manager.LoadHelpHtmlDirectory((directory.path / "missing").string()));
    CHECK_FALSE(manager.HasTopic("index"));
}

#ifndef _WIN32
TEST_CASE("HelpManager loads help from a Unicode directory", "[help]")
{
    auto directory = HelpDirectory{ wxString::FromUTF8("calchart-help-\xc3\xa9-") };
    directory.Write("index.html", "<html>Help index</html>");
    auto manager = HelpManager{};

    REQUIRE(manager.LoadHelpHtmlDirectory(directory.path.string()));
    CHECK(manager.HasTopic("index"));
}

TEST_CASE("HelpManager reports an unreadable subdirectory", "[help]")
{
    auto directory = HelpDirectory{};
    directory.Write("index.html", "<html>Help index</html>");
    auto const unreadable = directory.path / "unreadable";
    std::filesystem::create_directory(unreadable);
    std::filesystem::permissions(unreadable, std::filesystem::perms::none);
    if (access(unreadable.c_str(), R_OK) == 0) {
        std::filesystem::permissions(unreadable, std::filesystem::perms::owner_all);
        std::filesystem::remove(unreadable);
        SKIP("The current user can read directories without read permissions");
    }

    auto manager = HelpManager{};
    wxLogNull suppressExpectedError;
    CHECK_THROWS_AS(manager.LoadHelpHtmlDirectory(directory.path.string()), HelpFileError);
    CHECK_FALSE(manager.HasTopic("index"));
    std::filesystem::permissions(unreadable, std::filesystem::perms::owner_all);
    std::filesystem::remove(unreadable);
    REQUIRE(manager.LoadHelpHtmlDirectory(directory.path.string()));
    CHECK(manager.HasTopic("index"));
}

TEST_CASE("HelpManager throws on an unreadable HTML file without retaining partial content", "[help]")
{
    auto directory = HelpDirectory{};
    directory.Write("index.html", "<html>Help index</html>");
    auto manager = HelpManager{};
    REQUIRE(manager.LoadHelpHtmlDirectory(directory.path.string()));

    directory.Write("unreadable.html", "unreadable");
    auto const unreadable = directory.path / "unreadable.html";
    std::filesystem::permissions(unreadable, std::filesystem::perms::none);
    if (access(unreadable.c_str(), R_OK) == 0) {
        SKIP("The current user can read files without read permissions");
    }

    try {
        (void)manager.LoadHelpHtmlDirectory(directory.path.string());
        FAIL("Expected an error for an unreadable help file");
    } catch (HelpFileError const& error) {
        CHECK(std::string(error.what()).find(unreadable.string()) != std::string::npos);
    }
    CHECK_FALSE(manager.HasTopic("index"));
    CHECK_FALSE(manager.HasTopic("unreadable"));
    std::filesystem::permissions(unreadable, std::filesystem::perms::owner_read);
    REQUIRE(manager.LoadHelpHtmlDirectory(directory.path.string()));
    CHECK(manager.HasTopic("index"));
    CHECK(manager.HasTopic("unreadable"));
}
#endif
