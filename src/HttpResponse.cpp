#include "HttpResponse.h"
#include <sstream>

HttpResponse::HttpResponse(int code, const std::string& message)
    : statusCode(code), statusMessage(message) {}


std::string HttpResponse::toString() const {
    std::ostringstream out;

    // Status line
    out << version << " " << statusCode << " " << statusMessage << "\r\n";

    // Headers (do NOT force Connection here)
    for (const auto& [key, value] : headers) {
        out << key << ": " << value << "\r\n";
    }

    // HTTP/1.1 requires Content-Length
    out << "Content-Length: " << body.size() << "\r\n";

    // Default connection behavior (only if not specified)
    if (!headers.count("Connection")) {
        out << "Connection: close\r\n";
    }

    // End headers
    out << "\r\n";

    // Body
    out << body;

    return out.str();
}