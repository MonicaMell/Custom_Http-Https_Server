#include "HttpParser.h"
#include <sstream>
#include <algorithm>

// Convert method string to enum
static HttpMethod parseMethod(const std::string& m) {
    if (m == "GET") return HttpMethod::GET;
    if (m == "POST") return HttpMethod::POST;
    if (m == "PUT") return HttpMethod::PUT;
    if (m == "DELETE") return HttpMethod::DELETE_;
    return HttpMethod::UNKNOWN;
}

// Trim whitespace helper
static inline void trim(std::string& s) {
    while (!s.empty() && (s.back() == '\r' || s.back() == '\n' || s.back() == ' '))
        s.pop_back();
    while (!s.empty() && s[0] == ' ')
        s.erase(0, 1);
}

std::optional<HttpRequest> HttpParser::parse(const std::string& raw) {
    HttpRequest req;
    std::istringstream ss(raw);
    std::string line;

    // --------- REQUEST LINE ---------
    // Skip empty lines (browsers sometimes send these)
    while (std::getline(ss, line)) {
        trim(line);
        if (!line.empty())
            break;
    }

    if (line.empty()) {
        return std::nullopt; // still empty → invalid
    }

    std::istringstream rl(line);
    std::string methodStr, path, version;

    if (!(rl >> methodStr >> path >> version)) {
        // Incomplete request line? → try again once more
        std::string rest;
        if (std::getline(ss, rest)) {
            trim(rest);
            line += " " + rest;
            std::istringstream rl2(line);
            if (!(rl2 >> methodStr >> path >> version))
                return std::nullopt;
        } else {
            return std::nullopt;
        }
    }

    req.method = parseMethod(methodStr);
    req.path = path;
    req.version = version;

    // --------- HEADERS ---------
    while (std::getline(ss, line)) {
        trim(line);

        if (line.empty())
            break; // end of headers

        size_t pos = line.find(':');
        if (pos == std::string::npos)
            continue; // ignore malformed header line instead of failing!

        std::string key = line.substr(0, pos);
        std::string value = line.substr(pos + 1);
        trim(key);
        trim(value);

        req.headers[key] = value;
    }

    // --------- BODY ---------
    // For GET requests, simply read anything that remains.
    std::string body;
    while (std::getline(ss, line)) {
        body += line;
        body += "\n";
    }

    if (!body.empty() && body.back() == '\n')
        body.pop_back();

    req.body = body;

    return req;
}
