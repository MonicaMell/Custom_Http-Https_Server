#pragma once
#include "HttpRequest.h"
#include <optional>
#include <string>

class HttpParser {
public:
    static std::optional<HttpRequest> parse(const std::string& raw);
};
