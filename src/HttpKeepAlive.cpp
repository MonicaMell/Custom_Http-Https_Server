#include "HttpKeepAlive.h"
#include <algorithm>
#include <cctype>

static std::string lowerCopy(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c){ return (char)std::tolower(c); });
    return s;
}

static size_t findCI(const std::string& hay, const std::string& needleLower) {
    std::string h = lowerCopy(hay);
    return h.find(needleLower);
}

bool headerHasToken(const std::string& headerValue, const std::string& token) {
    std::string v = lowerCopy(headerValue);
    std::string t = lowerCopy(token);

    size_t pos = 0;
    while (pos < v.size()) {
        while (pos < v.size() && (v[pos] == ' ' || v[pos] == '\t' || v[pos] == ',')) pos++;
        size_t start = pos;
        while (pos < v.size() && v[pos] != ',') pos++;
        size_t end = pos;

        while (end > start && (v[end - 1] == ' ' || v[end - 1] == '\t')) end--;

        if (end > start && v.substr(start, end - start) == t) return true;
        if (pos < v.size() && v[pos] == ',') pos++;
    }
    return false;
}

bool shouldClose(const HttpRequest& req) {
    auto it = req.headers.find("Connection");
    if (it == req.headers.end()) it = req.headers.find("connection");

    if (it != req.headers.end()) {
        if (headerHasToken(it->second, "close")) return true;
        if (headerHasToken(it->second, "keep-alive")) return false;
    }

    if (req.version == "HTTP/1.0") return true;
    return false;
}

static bool parseContentLength(const std::string& headersPart, size_t& outLen) {
    size_t pos = findCI(headersPart, "\r\ncontent-length:");
    if (pos == std::string::npos) return false;

    size_t colon = headersPart.find(':', pos);
    if (colon == std::string::npos) return false;

    size_t v = colon + 1;
    while (v < headersPart.size() && (headersPart[v] == ' ' || headersPart[v] == '\t')) v++;

    size_t end = v;
    while (end < headersPart.size() && std::isdigit((unsigned char)headersPart[end])) end++;

    if (end == v) return false;

    outLen = (size_t)std::stoull(headersPart.substr(v, end - v));
    return true;
}

bool tryExtractRequest(
    std::string& inoutBuffer,
    size_t maxHeaderBytes,
    size_t maxBodyBytes,
    std::string& outRequest,
    int& outStatus,
    std::string& outMessage
) {
    outRequest.clear();
    outStatus = 0;
    outMessage.clear();

    size_t hdrEnd = inoutBuffer.find("\r\n\r\n");
    if (hdrEnd == std::string::npos) {
        if (inoutBuffer.size() > maxHeaderBytes) {
            outStatus = 431;
            outMessage = "Request Header Fields Too Large";
            return true;
        }
        return false;
    }

    size_t headerBytes = hdrEnd + 4;
    if (headerBytes > maxHeaderBytes) {
        outStatus = 431;
        outMessage = "Request Header Fields Too Large";
        return true;
    }

    size_t contentLen = 0;
    bool hasCL = parseContentLength(inoutBuffer.substr(0, hdrEnd), contentLen);

    if (hasCL && contentLen > maxBodyBytes) {
        outStatus = 413;
        outMessage = "Payload Too Large";
        return true;
    }

    size_t needTotal = headerBytes + (hasCL ? contentLen : 0);
    if (inoutBuffer.size() < needTotal) return false;

    outRequest = inoutBuffer.substr(0, needTotal);
    inoutBuffer.erase(0, needTotal);

    outStatus = 200;
    outMessage = "OK";
    return true;
}