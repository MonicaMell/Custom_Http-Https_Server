#pragma once
#include <string>
#include <unordered_map>

class HttpResponse {
public:
    int statusCode;
    std::string statusMessage;
    std::unordered_map<std::string, std::string> headers;
    std::string body;

    // Add HTTP version (missing in your version!)
    std::string version = "HTTP/1.1";

    HttpResponse(int code = 200, const std::string& message = "OK");

    std::string toString() const;
};
