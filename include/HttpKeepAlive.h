#pragma once
#include <string>
#include "HttpRequest.h"

bool headerHasToken(const std::string& headerValue, const std::string& token);
bool shouldClose(const HttpRequest& req);

bool tryExtractRequest(
    std::string& inoutBuffer,
    size_t maxHeaderBytes,
    size_t maxBodyBytes,
    std::string& outRequest,
    int& outStatus,
    std::string& outMessage
);
