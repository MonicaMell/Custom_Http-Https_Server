#pragma once
#include <openssl/ssl.h>
#include <string>

class TlsSocket {
public:
    TlsSocket(SSL_CTX* ctx, int fd);
    ~TlsSocket();

    TlsSocket(const TlsSocket&) = delete;
    TlsSocket& operator=(const TlsSocket&) = delete;

    bool handshake();
    int readSome(char* buf, int len);
    int writeSome(const char* buf, int len);

    int fd() const;

private:
    int fd_;
    SSL* ssl_;
};


