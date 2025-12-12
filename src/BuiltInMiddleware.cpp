#include "BuiltInMiddleware.h"
#include "Logger.h"
#include <chrono>
#include <cctype>

namespace {

static int hexVal(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    c = (char)std::tolower((unsigned char)c);
    if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
    return -1;
}

static std::string urlDecode(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (c == '+') out.push_back(' ');
        else if (c == '%' && i + 2 < s.size()) {
            int hi = hexVal(s[i + 1]);
            int lo = hexVal(s[i + 2]);
            if (hi >= 0 && lo >= 0) {
                out.push_back((char)((hi << 4) | lo));
                i += 2;
            } else out.push_back(c);
        } else out.push_back(c);
    }
    return out;
}

}

namespace BuiltIn {

Router::Middleware requestLogger() {
    return [](HttpRequest& req, HttpResponse&, bool& next) {
        LOG_INFO("MW Logger: " + req.methodAsString() + " " + req.path);
        next = true;
    };
}

Router::Middleware responseTimer() {
    return [](HttpRequest& req, HttpResponse& res, bool& next) {
        auto start = std::chrono::high_resolution_clock::now();
        next = true;
        auto end = std::chrono::high_resolution_clock::now();
        long ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
        res.headers["X-Response-Time"] = std::to_string(ms) + "ms";
    };
}

Router::Middleware requireHeader(const std::string& headerName) {
    return [headerName](HttpRequest& req, HttpResponse& res, bool& next) {
        auto it = req.headers.find(headerName);
        if (it == req.headers.end() || it->second.empty()) {
            res.statusCode = 401;
            res.statusMessage = "Unauthorized";
            res.body = "Unauthorized";
            res.headers["Content-Type"] = "text/plain";
            next = false;
            return;
        }
        next = true;
    };
}

Router::Middleware urlEncodedParser() {
    return [](HttpRequest& req, HttpResponse& res, bool& next) {
        auto it = req.headers.find("Content-Type");
        if (it == req.headers.end()) {
            next = true;
            return;
        }

        const std::string& ct = it->second;
        if (ct.find("application/x-www-form-urlencoded") == std::string::npos) {
            next = true;
            return;
        }

        req.form.clear();

        size_t pos = 0;
        while (pos < req.body.size()) {
            size_t amp = req.body.find('&', pos);
            std::string pair = req.body.substr(pos, amp == std::string::npos ? std::string::npos : amp - pos);

            size_t eq = pair.find('=');
            std::string key = (eq == std::string::npos) ? pair : pair.substr(0, eq);
            std::string val = (eq == std::string::npos) ? ""   : pair.substr(eq + 1);

            req.form[urlDecode(key)] = urlDecode(val);

            if (amp == std::string::npos) break;
            pos = amp + 1;
        }

        next = true;
    };
}

}