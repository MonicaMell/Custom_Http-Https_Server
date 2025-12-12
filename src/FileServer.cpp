#include "FileServer.h"
#include "MimeTypes.h"
#include "Logger.h"

#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

// -----------------------------------------------------
// Read entire file into string
// -----------------------------------------------------
static std::string readFileToString(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    if (!f) {
        LOG_ERROR("Failed to open file: " + p.string());
        return {};
    }

    return std::string((std::istreambuf_iterator<char>(f)),
                        std::istreambuf_iterator<char>());
}

// -----------------------------------------------------
// Prepare an HTTP error response using optional HTML page
// -----------------------------------------------------
static HttpResponse errorWithOptionalPage(
    int code,
    const std::string& message,
    const fs::path& root,
    const std::string& pageName)
{
    fs::path page = root / pageName;

    LOG_WARN("Static error response " +
             std::to_string(code) + " for page: " + page.string());

    HttpResponse res(code, message);

    if (fs::exists(page) && fs::is_regular_file(page)) {
        std::string content = readFileToString(page);
        if (!content.empty()) {
            res.body = content;
            res.headers["Content-Type"] = MimeTypes::getMimeType(page.string());
            return res;
        }
    }

    // Fallback to text response when page missing
    res.body = std::to_string(code) + " " + message;
    return res;
}

// -----------------------------------------------------
// Serve a static file with security checks
// -----------------------------------------------------
HttpResponse FileServer::serveFile(const std::string& root,
                                   const std::string& urlPath)
{
    fs::path rootPath(root);

    // Validate static root
    if (!fs::exists(rootPath) || !fs::is_directory(rootPath)) {
        LOG_ERROR("Static root invalid or missing: " + rootPath.string());
        return errorWithOptionalPage(500, "Server Error", rootPath, "500.html");
    }

    // Normalize path (ensure starts with '/')
    std::string pathPart = urlPath;
    if (pathPart.empty() || pathPart[0] != '/')
        pathPart = "/" + pathPart;

    fs::path requested = rootPath / pathPart.substr(1);

    // Compute canonical paths for security (../ protection)
    fs::path absRoot = fs::absolute(rootPath);
    fs::path absFile = fs::absolute(requested);

    std::string rootStr = absRoot.string();
    std::string fileStr = absFile.string();

    // SECURITY: Block directory traversal attempts
    if (fileStr.rfind(rootStr, 0) != 0) {
        LOG_WARN("Forbidden file access attempt: " + fileStr);
        return errorWithOptionalPage(403, "Forbidden", rootPath, "403.html");
    }

    // File not found
    if (!fs::exists(absFile) || fs::is_directory(absFile)) {
        LOG_WARN("Static file not found: " + fileStr);
        return errorWithOptionalPage(404, "Not Found", rootPath, "404.html");
    }

    // Read file content
    std::string content = readFileToString(absFile);
    if (content.empty()) {
        LOG_ERROR("Failed to read file: " + fileStr);
        return errorWithOptionalPage(500, "Server Error", rootPath, "500.html");
    }

    // SUCCESS
    LOG_INFO("Serving static file: " + fileStr);

    HttpResponse ok(200, "OK");
    ok.body = content;
    ok.headers["Content-Type"] = MimeTypes::getMimeType(absFile.string());

    return ok;
}