#pragma once
#include <string>
#include <unordered_map>

enum class HttpMethod { GET, POST, PUT, DELETE_, UNKNOWN };

struct HttpRequest {
    HttpMethod method = HttpMethod::UNKNOWN;
    std::string path;
    std::string version;
    std::unordered_map<std::string, std::string> headers;
    std::string body;

    std::unordered_map<std::string, std::string> form;

    std::string methodAsString() const {
        switch (method) {
            case HttpMethod::GET: return "GET";
            case HttpMethod::POST: return "POST";
            case HttpMethod::PUT: return "PUT";
            case HttpMethod::DELETE_: return "DELETE";
            default: return "UNKNOWN";
        }
    }
};