#include "Socket.h"
#include "Logger.h"

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
#include <cerrno>
#include <algorithm>
#include <sys/select.h>

Socket::ReadSomeResult Socket::readSome(int fd, int timeoutMs) {
    ReadSomeResult rr{false, false, 400, "Bad Request", ""};

    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(fd, &fds);

    timeval tv{};
    tv.tv_sec = timeoutMs / 1000;
    tv.tv_usec = (timeoutMs % 1000) * 1000;

    int r = select(fd + 1, &fds, nullptr, nullptr, &tv);
    if (r == 0) {
        rr.status = 408;
        rr.message = "Request Timeout";
        return rr;
    }
    if (r < 0) {
        if (errno == EINTR) {
            rr.status = 408;
            rr.message = "Request Timeout";
            return rr;
        }
        rr.status = 500;
        rr.message = "Internal Server Error";
        return rr;
    }

    char buf[4096];
    ssize_t n = recv(fd, buf, sizeof(buf), 0);
    if (n == 0) {
        rr.ok = true;
        rr.eof = true;
        return rr;
    }
    if (n < 0) {
        rr.status = 400;
        rr.message = "Bad Request";
        return rr;
    }

    rr.ok = true;
    rr.data.assign(buf, buf + n);
    return rr;
}


int Socket::createServerSocket(int port) {
    int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        LOG_ERROR("socket() failed");
        return -1;
    }

    int opt = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);

    if (bind(fd, (sockaddr*)&addr, sizeof(addr)) < 0) {
        LOG_ERROR("bind() failed");
        close(fd);
        return -1;
    }

    if (listen(fd, SOMAXCONN) < 0) {
        LOG_ERROR("listen() failed");
        close(fd);
        return -1;
    }

    return fd;
}

int Socket::acceptConnection(int serverFd) {
    sockaddr_in caddr{};
    socklen_t len = sizeof(caddr);
    int cfd = ::accept(serverFd, (sockaddr*)&caddr, &len);
    return cfd;
}

std::string Socket::readAll(int fd) {
    std::string out;
    char buf[4096];
    while (true) {
        ssize_t n = ::recv(fd, buf, sizeof(buf), 0);
        if (n <= 0) break;
        out.append(buf, buf + n);
    }
    return out;
}

void Socket::writeAll(int fd, const std::string& data) {
    const char* p = data.data();
    std::size_t left = data.size();
    while (left > 0) {
        ssize_t n = ::send(fd, p, left, 0);
        if (n <= 0) return;
        p += n;
        left -= static_cast<std::size_t>(n);
    }
}

static bool waitReadable(int fd, int timeoutMs) {
    fd_set rfds;
    FD_ZERO(&rfds);
    FD_SET(fd, &rfds);

    timeval tv{};
    tv.tv_sec = timeoutMs / 1000;
    tv.tv_usec = (timeoutMs % 1000) * 1000;

    int r = select(fd + 1, &rfds, nullptr, nullptr, &tv);
    return r > 0 && FD_ISSET(fd, &rfds);
}

static std::size_t parseContentLength(const std::string& headers) {
    auto pos = headers.find("\r\nContent-Length:");
    if (pos == std::string::npos) pos = headers.find("\r\ncontent-length:");
    if (pos == std::string::npos) return 0;

    pos = headers.find(':', pos);
    if (pos == std::string::npos) return 0;
    pos++;

    while (pos < headers.size() && (headers[pos] == ' ' || headers[pos] == '\t')) pos++;

    std::size_t end = pos;
    while (end < headers.size() && headers[end] >= '0' && headers[end] <= '9') end++;

    if (end == pos) return 0;
    return static_cast<std::size_t>(std::stoll(headers.substr(pos, end - pos)));
}

HttpReadResult Socket::readHttpRequest(int fd,
                                       std::size_t maxHeaderBytes,
                                       std::size_t maxBodyBytes,
                                       int timeoutMs)
{
    HttpReadResult rr;
    std::string buf;
    buf.reserve(std::min<std::size_t>(maxHeaderBytes, 8192));

    char tmp[4096];

    // ---- Read headers with timeout (Slowloris defense) ----
    while (true) {
        if (!waitReadable(fd, timeoutMs)) {
            rr.ok = false;
            rr.status = 408;
            rr.message = "Request Timeout";
            return rr;
        }

        ssize_t n = ::recv(fd, tmp, sizeof(tmp), 0);
        if (n <= 0) {
            rr.ok = false;
            rr.status = 400;
            rr.message = "Bad Request";
            return rr;
        }

        buf.append(tmp, tmp + n);

        if (buf.size() > maxHeaderBytes) {
            rr.ok = false;
            rr.status = 431;
            rr.message = "Request Header Fields Too Large";
            return rr;
        }

        auto marker = buf.find("\r\n\r\n");
        if (marker != std::string::npos) {
            // We have full headers (and maybe some body already)
            break;
        }
    }

    std::size_t headerEnd = buf.find("\r\n\r\n");
    std::size_t bodyStart = headerEnd + 4;

    std::string headers = buf.substr(0, headerEnd + 2);
    std::size_t contentLen = parseContentLength(headers);

    if (contentLen > maxBodyBytes) {
        rr.ok = false;
        rr.status = 413;
        rr.message = "Payload Too Large";
        return rr;
    }

    // ---- Read body if needed ----
    std::size_t haveBody = buf.size() - bodyStart;
    while (haveBody < contentLen) {
        if (!waitReadable(fd, timeoutMs)) {
            rr.ok = false;
            rr.status = 408;
            rr.message = "Request Timeout";
            return rr;
        }

        ssize_t n = ::recv(fd, tmp, sizeof(tmp), 0);
        if (n <= 0) {
            rr.ok = false;
            rr.status = 400;
            rr.message = "Bad Request";
            return rr;
        }

        buf.append(tmp, tmp + n);
        haveBody = buf.size() - bodyStart;

        if (haveBody > maxBodyBytes) {
            rr.ok = false;
            rr.status = 413;
            rr.message = "Payload Too Large";
            return rr;
        }
    }

    rr.ok = true;
    rr.data = buf;
    rr.status = 200;
    rr.message = "OK";
    return rr;
}
