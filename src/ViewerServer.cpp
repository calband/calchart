#include "ViewerServer.h"
#include "CalChartDoc.h"
#include "CalChartViewerHtml.h"
#include "RuntimeResources.h"
#include <filesystem>
#include <fstream>
#include <httplib.h>
#include <iostream>
#include <memory>
#include <mutex>
#include <nlohmann/json.hpp>
#include <thread>

#include <wx/filename.h>
#include <wx/stdpaths.h>

namespace {
// Get the path to viewer assets in the application bundle
std::string GetViewerAssetsPath()
{
#ifdef CMAKE_VIEWER_SOURCE_DIR
    // Debug build: use source directory
    return std::string(CMAKE_VIEWER_SOURCE_DIR);
#else
    // Release build: assets bundled in Resources
#ifdef __WXMSW__
    return (CalChart::RuntimeResources::Root() + wxFILE_SEP_PATH + "viewer").utf8_string();
#elif defined(__APPLE__)
    // macOS: Assets in CalChart.app/Contents/Resources/viewer/
    wxString resourcesDir = wxStandardPaths::Get().GetResourcesDir();
    wxString viewerPath = resourcesDir + wxFILE_SEP_PATH + "viewer";
    return viewerPath.utf8_string();
#else
    // Linux/Windows: Assets relative to executable
    wxFileName exePath(wxStandardPaths::Get().GetExecutablePath());
    wxString viewerPath = exePath.GetPath() + wxFILE_SEP_PATH + "viewer";
    return viewerPath.utf8_string();
#endif
#endif
}
} // namespace

class ViewerServer::Impl {
public:
    Impl()
        : mPort(1868)
        , mIsRunning(false)
        , mCurrentDoc(nullptr)
    {
    }

    ~Impl() { Stop(); }

    void Start(int port)
    {
        std::lock_guard<std::mutex> lock(mMutex);

        if (mIsRunning) {
            wxLogDebug("ViewerServer: Server already running on port %d", mPort);
            return;
        }

        mPort = port;
        mServer = std::make_unique<httplib::Server>();
        wxLogDebug("ViewerServer: Creating server on port %d", mPort);

        // Route: GET /api/show - returns the current show as JSON
        mServer->Get("/api/show", [this](const httplib::Request&, httplib::Response& res) {
            wxLogDebug("ViewerServer: GET /api/show requested");
            std::lock_guard<std::mutex> showLock(mMutex);

            if (mInjectedShowJson.has_value()) {
                wxLogDebug("ViewerServer: Serving injected show JSON (%zu bytes)", mInjectedShowJson->size());
                res.set_content(*mInjectedShowJson, "application/json");
                res.status = 200;
                return;
            }

            if (!mCurrentDoc) {
                wxLogDebug("ViewerServer: No current doc loaded");
                res.set_content(R"({"error": "No show loaded"})", "application/json");
                res.status = 400;
                return;
            }

            try {
                wxLogDebug("ViewerServer: Generating show JSON from CalChartDoc...");

                // Get the viewer JSON from the document
                auto response = mCurrentDoc->toViewerJSON();

                res.set_content(response.dump(4), "application/json");
                res.status = 200;
                wxLogDebug("ViewerServer: /api/show response sent successfully");
            } catch (const std::exception& e) {
                wxLogError("ViewerServer: Exception in /api/show: %s", e.what());
                nlohmann::json error;
                error["error"] = e.what();
                res.set_content(error.dump(), "application/json");
                res.status = 500;
            }
        });

        // Route: GET /api/beats - returns beats timing data as JSON
        mServer->Get("/api/beats", [this](const httplib::Request&, httplib::Response& res) {
            wxLogDebug("ViewerServer: GET /api/beats requested");
            std::lock_guard<std::mutex> beatsLock(mMutex);

            if (mInjectedBeatsJson.has_value()) {
                wxLogDebug("ViewerServer: Serving injected beats JSON (%zu bytes)", mInjectedBeatsJson->size());
                res.set_content(*mInjectedBeatsJson, "application/json");
                res.status = 200;
                return;
            }

            if (!mCurrentDoc) {
                wxLogDebug("ViewerServer: No current doc loaded for beats");
                res.set_content(R"({"error": "No show loaded"})", "application/json");
                res.status = 400;
                return;
            }

            try {
                wxLogDebug("ViewerServer: Generating beats JSON from CalChartDoc...");

                // Get the beats JSON from the document
                auto response = mCurrentDoc->toViewerBeatsJSON();

                res.set_content(response.dump(4), "application/json");
                res.status = 200;
                wxLogDebug("ViewerServer: /api/beats response sent successfully");
            } catch (const std::exception& e) {
                wxLogError("ViewerServer: Exception in /api/beats: %s", e.what());
                nlohmann::json error;
                error["error"] = e.what();
                res.set_content(error.dump(), "application/json");
                res.status = 500;
            }
        });

        // Route: GET /api/status - health check
        mServer->Get("/api/status", [](const httplib::Request&, httplib::Response& res) {
            wxLogDebug("ViewerServer: GET /api/status requested");
            res.set_content(R"({"status": "ok"})", "application/json");
            res.status = 200;
        });

        // Route: GET / - serve viewer HTML
        mServer->Get("/", [](const httplib::Request&, httplib::Response& res) {
            wxLogDebug("ViewerServer: GET / requested");
            auto html = CalChart::ViewerHtml::GetViewerHtml();
#ifdef CMAKE_VIEWER_SOURCE_DIR
            wxLogDebug("ViewerServer: Serving from filesystem: %s", CMAKE_VIEWER_SOURCE_DIR);
#else
            wxLogDebug("ViewerServer: Serving embedded HTML");
#endif
            res.set_content(html, "text/html");
            res.status = 200;
            wxLogDebug("ViewerServer: Root page served");
        });

        // Route: GET /viewer - same as /
        mServer->Get("/viewer", [](const httplib::Request&, httplib::Response& res) {
            wxLogDebug("ViewerServer: GET /viewer requested");
            auto html = CalChart::ViewerHtml::GetViewerHtml();
            res.set_content(html, "text/html");
            res.status = 200;
        });

        // Serve static files (CSS, JS, images) from viewer assets directory
        // Works in both debug (from source) and release (from bundled Resources)
        mServer->Get(R"(.+\.(css|js|png|jpg|jpeg|gif|svg|ico|json|woff|woff2|ttf|eot))",
            [](const httplib::Request& req, httplib::Response& res) {
                auto viewerAssetsPath = GetViewerAssetsPath();
                auto path = viewerAssetsPath + req.path;

                wxLogDebug("ViewerServer: Static asset requested: %s", path.c_str());

#ifdef __WXMSW__
                std::ifstream file(std::filesystem::path(wxString::FromUTF8(path).ToStdWstring()), std::ios::binary);
#else
                std::ifstream file(path, std::ios::binary);
#endif
                if (file) {
                    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

                    // Set content type based on extension
                    auto ext = req.path.substr(req.path.find_last_of('.') + 1);
                    std::string contentType = "application/octet-stream";
                    if (ext == "css")
                        contentType = "text/css";
                    else if (ext == "js")
                        contentType = "application/javascript";
                    else if (ext == "json")
                        contentType = "application/json";
                    else if (ext == "png")
                        contentType = "image/png";
                    else if (ext == "jpg" || ext == "jpeg")
                        contentType = "image/jpeg";
                    else if (ext == "gif")
                        contentType = "image/gif";
                    else if (ext == "svg")
                        contentType = "image/svg+xml";
                    else if (ext == "ico")
                        contentType = "image/x-icon";
                    else if (ext == "woff" || ext == "woff2")
                        contentType = "font/woff";
                    else if (ext == "ttf")
                        contentType = "font/ttf";
                    else if (ext == "eot")
                        contentType = "application/vnd.ms-fontobject";

                    res.set_content(content, contentType.c_str());
                    res.status = 200;
                } else {
                    wxLogWarning("ViewerServer: Static asset not found: %s", path.c_str());
                    res.status = 404;
                    res.set_content("File not found", "text/plain");
                }
            });
        wxLogDebug("ViewerServer: Configured to serve static files from %s", GetViewerAssetsPath().c_str());

        // Start the server in a background thread
        mThread = std::thread([this]() {
            wxLogDebug("ViewerServer: Thread started, calling listen() on port %d", mPort);
            bool result = mServer->listen("localhost", mPort);
            wxLogDebug("ViewerServer: listen() returned: %d", result);
        });

        // Give the server a moment to start
        std::this_thread::sleep_for(std::chrono::milliseconds(100));

        mIsRunning = true;
        wxLogDebug("ViewerServer: Server started successfully on localhost:%d", mPort);
    }

    void Stop()
    {
        {
            std::lock_guard<std::mutex> lock(mMutex);

            if (!mIsRunning) {
                return;
            }

            mIsRunning = false;

            // Signal the server to stop, but don't destroy it yet
            if (mServer) {
                mServer->stop();
            }
        }

        // Wait for the thread to finish (outside the lock to avoid deadlock)
        if (mThread.joinable()) {
            mThread.join();
        }

        // Now it's safe to destroy the server
        {
            std::lock_guard<std::mutex> lock(mMutex);
            mServer.reset();
        }
    }

    bool IsRunning() const
    {
        std::lock_guard<std::mutex> lock(mMutex);
        return mIsRunning;
    }

    int GetPort() const
    {
        std::lock_guard<std::mutex> lock(mMutex);
        return mPort;
    }

    void SetCurrentDoc(CalChartDoc* doc)
    {
        std::lock_guard<std::mutex> lock(mMutex);
        mCurrentDoc = doc;
    }

    void SetInjectedShowJson(std::string json)
    {
        std::lock_guard<std::mutex> lock(mMutex);
        if (json.empty()) {
            mInjectedShowJson.reset();
            return;
        }
        mInjectedShowJson = std::move(json);
    }

    void SetInjectedBeatsJson(std::string json)
    {
        std::lock_guard<std::mutex> lock(mMutex);
        if (json.empty()) {
            mInjectedBeatsJson.reset();
            return;
        }
        mInjectedBeatsJson = std::move(json);
    }

private:
    mutable std::mutex mMutex;
    std::unique_ptr<httplib::Server> mServer;
    std::thread mThread;
    int mPort;
    bool mIsRunning;
    CalChartDoc* mCurrentDoc;
    std::optional<std::string> mInjectedShowJson;
    std::optional<std::string> mInjectedBeatsJson;
};

ViewerServer::ViewerServer()
    : mImpl(std::make_unique<Impl>())
{
}

ViewerServer::~ViewerServer() = default;

void ViewerServer::Start(int port) { mImpl->Start(port); }

void ViewerServer::Stop() { mImpl->Stop(); }

bool ViewerServer::IsRunning() const { return mImpl->IsRunning(); }

int ViewerServer::GetPort() const { return mImpl->GetPort(); }

void ViewerServer::SetCurrentDoc(CalChartDoc* doc) { mImpl->SetCurrentDoc(doc); }

void ViewerServer::SetInjectedShowJson(std::string json) { mImpl->SetInjectedShowJson(std::move(json)); }

void ViewerServer::SetInjectedBeatsJson(std::string json) { mImpl->SetInjectedBeatsJson(std::move(json)); }

std::string ViewerServer::GetViewerUrl() const { return "http://localhost:" + std::to_string(GetPort()) + "/"; }
