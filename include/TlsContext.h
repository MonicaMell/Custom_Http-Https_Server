#pragma once
#include <openssl/ssl.h>
#include <string>

class TlsContext {
public:
    TlsContext();
    ~TlsContext();

    TlsContext(const TlsContext&) = delete;
    TlsContext& operator=(const TlsContext&) = delete;

    bool initServer(const std::string& certFile, const std::string& keyFile);
    SSL_CTX* raw() const;

private:
    SSL_CTX* ctx_;
};
