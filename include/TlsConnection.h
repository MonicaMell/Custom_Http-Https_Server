#pragma once
#include <openssl/ssl.h>
#include <string>


class TlsConnection {
public:
    TlsConnection(SSL_CTX* ctx, int fd);
    ~TlsConnection();

    TlsConnection(const TlsConnection&) = delete;
    TlsConnection& operator=(const TlsConnection&) = delete;

    bool handshake();

    struct ReadResult {
        bool ok;
        int status;
        std::string message;
        std::string data;
    };

    struct ReadSomeResult {
    bool ok;
    bool eof;
    int status;
    std::string message;
    std::string data;
    };

    ReadSomeResult readSome(int timeoutMs);
    bool isTls() const { return true; }


    ReadResult readHttpRequest(size_t maxHeaderBytes, size_t maxBodyBytes, int timeoutMs);
    bool writeAll(const std::string& s);

    int fd() const;

private:
    bool waitReadable(int timeoutMs);

    SSL* ssl_;
    int fd_;
};

