#include "TcpServer.h"
#include "Socket.h"
#include "HttpParser.h"
#include "HttpResponse.h"
#include "FileServer.h"
#include "Router.h"
#include "ThreadPool.h"
#include "Logger.h"
#include "Metrics.h"
#include "RateLimiter.h"
#include "BuiltInMiddleware.h"
#include "TlsConnection.h"


#include <unistd.h>
#include <fcntl.h>
#include <filesystem>
#include <sys/select.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <cstdlib>
#include <cctype>


static Router router;

static std::string toLower(std::string s) {
    for (char& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}


static std::string toLowerCopy(std::string s) {
    for (char& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

static std::string connHeader(const HttpRequest& req) {
    auto it = req.headers.find("Connection");
    if (it != req.headers.end()) return it->second;
    it = req.headers.find("connection");
    if (it != req.headers.end()) return it->second;
    return "";
}

static bool headerHasToken(const std::string& headerValue, const std::string& token) {
    std::string v = toLowerCopy(headerValue);
    std::string t = toLowerCopy(token);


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

static bool shouldKeepAlive(const HttpRequest& req) {
    auto it = req.headers.find("Connection");
    if (req.version == "HTTP/1.1") {
        if (it != req.headers.end() && it->second == "close")
            return false;
        return true;
    }
    if (req.version == "HTTP/1.0") {
        if (it != req.headers.end() && it->second == "keep-alive")
            return true;
        return false;
    }
    return false;
}

static bool shouldCloseConn(const HttpRequest& req) {
    std::string v = req.version;
    std::string c = connHeader(req);


    if (!c.empty() && headerHasToken(c, "close")) return true;


    if (v == "HTTP/1.0") {
        return !headerHasToken(c, "keep-alive");
    }
    return false; // HTTP/1.1 default keep-alive
}

static bool tryExtractRequest(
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
    bool hasCL = false;


    {
        std::string headersPart = inoutBuffer.substr(0, hdrEnd);
        std::string low = toLowerCopy(headersPart);
        size_t pos = low.find("\r\ncontent-length:");
        if (pos != std::string::npos) {
            size_t colon = headersPart.find(':', pos);
            if (colon != std::string::npos) {
                size_t v = colon + 1;
                while (v < headersPart.size() && (headersPart[v] == ' ' || headersPart[v] == '\t')) v++;
                size_t end = v;
                while (end < headersPart.size() && std::isdigit((unsigned char)headersPart[end])) end++;
                if (end > v) {
                    contentLen = (size_t)std::stoull(headersPart.substr(v, end - v));
                    hasCL = true;
                    if (contentLen > maxBodyBytes) {
                        outStatus = 413;
                        outMessage = "Payload Too Large";
                        return true;
                    }
                }
            }
        }
    }


    size_t needTotal = headerBytes + (hasCL ? contentLen : 0);
    if (inoutBuffer.size() < needTotal) return false;


    outRequest = inoutBuffer.substr(0, needTotal);
    inoutBuffer.erase(0, needTotal);


    outStatus = 200;
    outMessage = "OK";
    return true;
}

static bool shouldClose(const HttpRequest& req) {
    auto it = req.headers.find("Connection");
    if (it != req.headers.end()) {
        if (headerHasToken(it->second, "close")) return true;
    }
    return false;
}


static std::string resolveStaticRoot(const std::string& root) {
    namespace fs = std::filesystem;
    fs::path cwd = fs::current_path();
    fs::path proj = cwd.parent_path();


    fs::path r(root);
    if (r.is_absolute()) return r.string();


    fs::path c1 = proj / r;
    if (fs::exists(c1)) return c1.string();


    fs::path c2 = cwd / r;
    if (fs::exists(c2)) return c2.string();


    return (proj / "static").string();
}


static std::string getClientIp(int clientFd) {
    sockaddr_in addr{};
    socklen_t len = sizeof(addr);
    if (getpeername(clientFd, (sockaddr*)&addr, &len) != 0) return "unknown";


    char ip[INET_ADDRSTRLEN];
    const char* p = inet_ntop(AF_INET, &addr.sin_addr, ip, sizeof(ip));
    return p ? std::string(p) : "unknown";
}


TcpServer::TcpServer(const Config& cfg)
    : port_(cfg.port),
      serverFd_(-1),
      running_(true),
      staticRoot_(resolveStaticRoot(cfg.staticRoot)),
      threadCount_(cfg.threads),
      maxHeaderBytes_(cfg.maxHeaderBytes),
      maxBodyBytes_(cfg.maxBodyBytes),
      readTimeoutMs_(cfg.readTimeoutMs),
      limiter_(cfg.rateRps, cfg.rateBurst),
      httpsFd_(-1),
      httpsPort_(cfg.httpsPort),
      httpsEnabled_(cfg.httpsEnabled),
      redirectHttpToHttps_(cfg.redirectHttpToHttps)
{
    serverFd_ = Socket::createServerSocket(port_);


    LOG_INFO("TCP server created. Listening on port " + std::to_string(port_));
    LOG_INFO("Static directory resolved to: " + staticRoot_);
    LOG_INFO("Security: maxHeaderBytes=" + std::to_string(maxHeaderBytes_) +
             " maxBodyBytes=" + std::to_string(maxBodyBytes_) +
             " timeoutMs=" + std::to_string(readTimeoutMs_));
    LOG_INFO("RateLimit: rps=" + std::to_string(cfg.rateRps) +
             " burst=" + std::to_string(cfg.rateBurst));


    if (httpsEnabled_) {
        if (!tls_.initServer(cfg.certFile, cfg.keyFile)) {
            LOG_ERROR("TLS init failed. HTTPS will not start.");
            std::exit(1);
        }


        httpsFd_ = Socket::createServerSocket(httpsPort_);
        LOG_INFO("HTTPS enabled. Listening on port " + std::to_string(httpsPort_));
    }


    int pipefd[2];
    if (pipe(pipefd) == -1) {
        LOG_ERROR("Failed to create wakeup pipe");
        std::exit(1);
    }
    wakeupReadFd_ = pipefd[0];
    wakeupFd_     = pipefd[1];


    router.use(BuiltIn::requestLogger());
    router.use(BuiltIn::responseTimer());


    router.get("/metrics.json", {}, [](HttpRequest&, HttpResponse& res) {
        res.body = Metrics::instance().toJson();
        res.headers["Content-Type"] = "application/json";
    });


    router.get("/dashboard", {}, [](HttpRequest&, HttpResponse& res) {
        res.body = Metrics::instance().toHtml();
        res.headers["Content-Type"] = "text/html";
    });


    router.get("/hello",
        { BuiltIn::requireHeader("X-Auth") },
        [](HttpRequest&, HttpResponse& res) {
            res.statusCode = 200;
            res.statusMessage = "OK";
            res.body = "Hello from GET /hello!";
            res.headers["Content-Type"] = "text/plain";
        }
    );


    router.post("/submit",
        { BuiltIn::requireHeader("X-Auth"), BuiltIn::urlEncodedParser() },
        [](HttpRequest& req, HttpResponse& res) {
            res.statusCode = 200;
            res.statusMessage = "OK";
            res.headers["Content-Type"] = "text/plain";
            res.body = "POST received; fields=" + std::to_string(req.form.size());
        }
    );
}


void TcpServer::wakeupSelect() {
    char c = 'x';
    write(wakeupFd_, &c, 1);
}

void TcpServer::stop() {
    LOG_WARN("TcpServer::stop() called — graceful shutdown requested.");
    running_ = false;
    if (serverFd_ >= 0) close(serverFd_);
    if (httpsFd_ >= 0) close(httpsFd_);
    wakeupSelect();
}



void TcpServer::start() {
    LOG_INFO("TcpServer::start() — server entering main loop.");

    int flags = fcntl(serverFd_, F_GETFL, 0);
    fcntl(serverFd_, F_SETFL, flags | O_NONBLOCK);

    if (httpsEnabled_ && httpsFd_ >= 0) {
        int f2 = fcntl(httpsFd_, F_GETFL, 0);
        fcntl(httpsFd_, F_SETFL, f2 | O_NONBLOCK);
    }

    ThreadPool pool(threadCount_);
    LOG_INFO("ThreadPool started with " + std::to_string(threadCount_) + " threads.");

    auto processOne = [&](const std::string& raw, const std::string& ip, bool isTls) -> HttpResponse {
        auto reqOpt = HttpParser::parse(raw);
        if (!reqOpt) {
            HttpResponse r(400, "Bad Request");
            r.body = "Malformed request";
            r.headers["Content-Type"] = "text/plain";
            r.headers["Connection"] = "close";
            return r;
        }

        HttpRequest req = *reqOpt;
        LOG_INFO("Request from " + ip + ": " + req.methodAsString() + " " + req.path);

        if (redirectHttpToHttps_ && !isTls && httpsEnabled_) {
            std::string host = "localhost";
            auto it = req.headers.find("Host");
            if (it != req.headers.end() && !it->second.empty()) host = it->second;
            auto it2 = req.headers.find("host");
            if (it2 != req.headers.end() && !it2->second.empty()) host = it2->second;

            auto colon = host.find(':');
            if (colon != std::string::npos) host = host.substr(0, colon);

            HttpResponse r(301, "Moved Permanently");
            r.headers["Location"] = "https://" + host + ":" + std::to_string(httpsPort_) + req.path;
            r.body = "Redirecting to HTTPS";
            r.headers["Content-Type"] = "text/plain";
            r.headers["Connection"] = "close";
            return r;
        }

        HttpResponse response;
        if (req.path == "/" || req.path.empty()) {
            response = FileServer::serveFile(staticRoot_, "/index.html");
        } else {
            response = router.route(req);
            if (response.statusCode == 404) response = FileServer::serveFile(staticRoot_, req.path);
        }

        response.headers["Connection"] = shouldCloseConn(req) ? "close" : "keep-alive";
        return response;
    };

    auto servePlain = [&](int clientFd, const std::string& ip) {
        pool.enqueue([=, this]() {
            std::string buf;
            buf.reserve(8192);

            while (true) {
                Metrics::instance().onRequestStart();

                std::string one;
                int st = 0;
                std::string msg;

                while (true) {
                    bool extracted = tryExtractRequest(buf, maxHeaderBytes_, maxBodyBytes_, one, st, msg);
                    if (extracted) break;

                    auto chunk = Socket::readSome(clientFd, readTimeoutMs_);
                    if (!chunk.ok) {
                        Metrics::instance().onRequestEnd(400);
                        close(clientFd);
                        return;
                    }

                    if (chunk.eof) {
                        Metrics::instance().onRequestEnd(200);
                        close(clientFd);
                        return;
                    }

                    buf += chunk.data;
                }

                HttpResponse response;
                if (st != 200) {
                    response = HttpResponse(st, msg);
                    response.body = std::to_string(st) + " " + msg;
                    response.headers["Content-Type"] = "text/plain";
                    response.headers["Connection"] = "close";
                } else {
                    response = processOne(one, ip, false);
                }

                Metrics::instance().onRequestEnd(response.statusCode);

                Socket::writeAll(clientFd, response.toString());

                auto it = response.headers.find("Connection");
                if (it != response.headers.end() && headerHasToken(it->second, "close")) {
                    close(clientFd);
                    return;
                }
            }
        });
    };

    auto serveTls = [&](int clientFd, const std::string& ip) {
        pool.enqueue([=, this]() {
            TlsConnection conn(tls_.raw(), clientFd);
            if (!conn.handshake()) return;

            std::string buf;
            buf.reserve(8192);

            while (true) {
                Metrics::instance().onRequestStart();

                std::string one;
                int st = 0;
                std::string msg;

                while (true) {
                    bool extracted = tryExtractRequest(buf, maxHeaderBytes_, maxBodyBytes_, one, st, msg);
                    if (extracted) break;

                    auto chunk = conn.readSome(readTimeoutMs_);
                    if (!chunk.ok) {
                        Metrics::instance().onRequestEnd(400);
                        return;
                    }

                    if (chunk.eof) {
                        Metrics::instance().onRequestEnd(200);
                        return;
                    }

                    buf += chunk.data;
                }

                HttpResponse response;
                if (st != 200) {
                    response = HttpResponse(st, msg);
                    response.body = std::to_string(st) + " " + msg;
                    response.headers["Content-Type"] = "text/plain";
                    response.headers["Connection"] = "close";
                } else {
                    response = processOne(one, ip, true);
                }

                Metrics::instance().onRequestEnd(response.statusCode);

                if (!conn.writeAll(response.toString())) return;

                auto it = response.headers.find("Connection");
                if (it != response.headers.end() && headerHasToken(it->second, "close")) {
                    return;
                }
            }
        });
    };

    while (running_) {
        fd_set readfds;
        FD_ZERO(&readfds);

        FD_SET(serverFd_, &readfds);
        FD_SET(wakeupReadFd_, &readfds);

        int maxfd = std::max(serverFd_, wakeupReadFd_);

        if (httpsEnabled_ && httpsFd_ >= 0) {
            FD_SET(httpsFd_, &readfds);
            maxfd = std::max(maxfd, httpsFd_);
        }

        timeval timeout{0, 500000};
        int ready = select(maxfd + 1, &readfds, nullptr, nullptr, &timeout);
        if (!running_) break;

        if (ready < 0) {
            if (errno == EINTR) continue;
            continue;
        }

        if (FD_ISSET(wakeupReadFd_, &readfds)) {
            char b[8];
            read(wakeupReadFd_, b, sizeof(b));
            continue;
        }

        if (FD_ISSET(serverFd_, &readfds)) {
            int clientFd = Socket::acceptConnection(serverFd_);
            if (clientFd >= 0) {
                std::string ip = getClientIp(clientFd);

                if (!limiter_.allow(ip)) {
                    HttpResponse r(429, "Too Many Requests");
                    r.body = "429 Too Many Requests";
                    r.headers["Content-Type"] = "text/plain";
                    r.headers["Connection"] = "close";
                    Socket::writeAll(clientFd, r.toString());
                    close(clientFd);
                } else {
                    servePlain(clientFd, ip);
                }
            }
        }

        if (httpsEnabled_ && httpsFd_ >= 0 && FD_ISSET(httpsFd_, &readfds)) {
            int clientFd = Socket::acceptConnection(httpsFd_);
            if (clientFd >= 0) {
                std::string ip = getClientIp(clientFd);
                if (!limiter_.allow(ip)) {
                    close(clientFd);
                } else {
                    serveTls(clientFd, ip);
                }
            }
        }
    }

    LOG_INFO("TcpServer main loop exited.");
}
