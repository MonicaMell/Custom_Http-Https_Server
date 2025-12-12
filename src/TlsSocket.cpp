#include "TlsSocket.h"
#include "Logger.h"
#include <unistd.h>

TlsSocket::TlsSocket(SSL_CTX* ctx, int fd) : fd_(fd), ssl_(nullptr) {
    ssl_ = SSL_new(ctx);
    if (ssl_) SSL_set_fd(ssl_, fd_);
}

TlsSocket::~TlsSocket() {
    if (ssl_) {
        SSL_shutdown(ssl_);
        SSL_free(ssl_);
    }
    if (fd_ >= 0) close(fd_);
}

bool TlsSocket::handshake() {
    if (!ssl_) return false;
    int r = SSL_accept(ssl_);
    if (r != 1) {
        LOG_WARN("TLS: handshake failed");
        return false;
    }
    return true;
}

int TlsSocket::readSome(char* buf, int len) {
    if (!ssl_) return -1;
    return SSL_read(ssl_, buf, len);
}

int TlsSocket::writeSome(const char* buf, int len) {
    if (!ssl_) return -1;
    return SSL_write(ssl_, buf, len);
}

int TlsSocket::fd() const {
    return fd_;
}


