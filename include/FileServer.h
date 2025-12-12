#pragma once
#include <string>
#include "HttpResponse.h"

class FileServer {
public:
    static HttpResponse serveFile(const std::string& root, const std::string& urlPath);
};
