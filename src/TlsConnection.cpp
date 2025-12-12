#include "TlsConnection.h"
#include "Logger.h"
#include <sys/select.h>
#include <unistd.h>

TlsConnection::TlsConnection(SSL_CTX* ctx, int fd) : ssl_(nullptr), fd_(fd) {
    ssl_ = SSL_new(ctx);
    if (ssl_) SSL_set_fd(ssl_, fd_);
}

TlsConnection::~TlsConnection() {
    if (ssl_) {
        SSL_shutdown(ssl_);
        SSL_free(ssl_);
    }
    if (fd_ >= 0) close(fd_);
}


bool TlsConnection::handshake() {
    if (!ssl_) return false;

    while (true) {
        int r = SSL_accept(ssl_);
        if (r == 1) {
            return true; // handshake complete
        }

        int err = SSL_get_error(ssl_, r);

        if (err == SSL_ERROR_WANT_READ) {
            if (!waitReadable(5000)) {
                LOG_WARN("TLS handshake timeout (WANT_READ)");
                return false;
            }
            continue;
        }

        if (err == SSL_ERROR_WANT_WRITE) {
            continue;
        }

        LOG_WARN("TLS: SSL_accept failed, err=" + std::to_string(err));
        return false;
    }
}


bool TlsConnection::waitReadable(int timeoutMs) {
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(fd_, &fds);

    timeval tv{};
    tv.tv_sec = timeoutMs / 1000;
    tv.tv_usec = (timeoutMs % 1000) * 1000;

    int r = select(fd_ + 1, &fds, nullptr, nullptr, &tv);
    return r > 0 && FD_ISSET(fd_, &fds);
}

TlsConnection::ReadResult TlsConnection::readHttpRequest(size_t maxHeaderBytes, size_t maxBodyBytes, int timeoutMs) {
    ReadResult rr{false, 400, "Bad Request", ""};

    std::string buf;
    buf.reserve(4096);

    auto readMore = [&](char* tmp, int cap) -> int {
        int r = SSL_read(ssl_, tmp, cap);
        if (r > 0) return r;
        int e = SSL_get_error(ssl_, r);
        if (e == SSL_ERROR_WANT_READ) return 0;
        return -1;
    };

    size_t headerEnd = std::string::npos;
    int contentLen = 0;
    bool hasContentLen = false;

    char tmp[4096];

    while (true) {
        if (!waitReadable(timeoutMs)) {
            rr.status = 408;
            rr.message = "Request Timeout";
            return rr;
        }

        int n = readMore(tmp, (int)sizeof(tmp));
        if (n < 0) {
            rr.status = 400;
            rr.message = "Bad Request";
            return rr;
        }
        if (n == 0) continue;

        buf.append(tmp, tmp + n);

        if (headerEnd == std::string::npos) {
            headerEnd = buf.find("\r\n\r\n");
            if (headerEnd != std::string::npos) {
                size_t headerBytes = headerEnd + 4;
                if (headerBytes > maxHeaderBytes) {
                    rr.status = 431;
                    rr.message = "Request Header Fields Too Large";
                    return rr;
                }

                std::string headersPart = buf.substr(0, headerEnd);
                auto pos = headersPart.find("\r\nContent-Length:");
                if (pos == std::string::npos) pos = headersPart.find("\r\ncontent-length:");
                if (pos != std::string::npos) {
                    size_t p = headersPart.find(':', pos);
                    if (p != std::string::npos) {
                        size_t v = p + 1;
                        while (v < headersPart.size() && (headersPart[v] == ' ' || headersPart[v] == '\t')) v++;
                        size_t end = v;
                        while (end < headersPart.size() && headersPart[end] >= '0' && headersPart[end] <= '9') end++;
                        if (end > v) {
                            contentLen = std::stoi(headersPart.substr(v, end - v));
                            hasContentLen = true;
                            if ((size_t)contentLen > maxBodyBytes) {
                                rr.status = 413;
                                rr.message = "Payload Too Large";
                                return rr;
                            }
                        }
                    }
                }
            }
        }

        if (headerEnd != std::string::npos) {
            size_t headerBytes = headerEnd + 4;
            size_t haveBody = buf.size() - headerBytes;
            size_t needBody = hasContentLen ? (size_t)contentLen : 0;

            if (!hasContentLen) {
                rr.ok = true;
                rr.status = 200;
                rr.message = "OK";
                rr.data = buf;
                return rr;
            }

            if (haveBody >= needBody) {
                rr.ok = true;
                rr.status = 200;
                rr.message = "OK";
                rr.data = buf.substr(0, headerBytes + needBody);
                return rr;
            }
        }

        if (buf.size() > maxHeaderBytes + maxBodyBytes) {
            rr.status = 413;
            rr.message = "Payload Too Large";
            return rr;
        }
    }
}

bool TlsConnection::writeAll(const std::string& s) {
    size_t off = 0;
    while (off < s.size()) {
        int n = SSL_write(ssl_, s.data() + off, (int)(s.size() - off));
        if (n <= 0) {
            int e = SSL_get_error(ssl_, n);
            LOG_WARN("TLS: SSL_write failed, err=" + std::to_string(e));
            return false;
        }
        off += (size_t)n;
    }
    return true;
}

int TlsConnection::fd() const {
    return fd_;
}

TlsConnection::ReadSomeResult TlsConnection::readSome(int timeoutMs) {
    ReadSomeResult rr{false, false, 400, "Bad Request", ""};

    while (true) {
        if (!waitReadable(timeoutMs)) {
            rr.status = 408;
            rr.message = "Request Timeout";
            return rr;
        }

        char tmp[4096];
        int n = SSL_read(ssl_, tmp, (int)sizeof(tmp));
        if (n > 0) {
            rr.ok = true;
            rr.data.assign(tmp, tmp + n);
            return rr;
        }

        int e = SSL_get_error(ssl_, n);

        if (e == SSL_ERROR_WANT_READ) continue;
        if (e == SSL_ERROR_WANT_WRITE) continue;

        if (e == SSL_ERROR_ZERO_RETURN) {
            rr.ok = true;
            rr.eof = true;
            return rr;
        }

        rr.status = 400;
        rr.message = "Bad Request";
        return rr;
    }
}