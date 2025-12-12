
#include "TlsContext.h"
#include "Logger.h"
#include <openssl/err.h>

TlsContext::TlsContext() : ctx_(nullptr) {}

TlsContext::~TlsContext() {
    if (ctx_) SSL_CTX_free(ctx_);
}


bool TlsContext::initServer(const std::string& certFile, const std::string& keyFile) {
    SSL_library_init();
    SSL_load_error_strings();
    OpenSSL_add_ssl_algorithms();

    const SSL_METHOD* method = TLS_server_method();
    ctx_ = SSL_CTX_new(method);
    if (!ctx_) {
        LOG_ERROR("TLS: SSL_CTX_new failed");
        return false;
    }

    SSL_CTX_set_min_proto_version(ctx_, TLS1_2_VERSION);

    SSL_CTX_set_options(ctx_, SSL_OP_NO_SSLv2 | SSL_OP_NO_SSLv3 | SSL_OP_NO_TLSv1 | SSL_OP_NO_TLSv1_1);

    if (SSL_CTX_use_certificate_file(ctx_, certFile.c_str(), SSL_FILETYPE_PEM) != 1) {
        LOG_ERROR("TLS: failed to load certificate: " + certFile);
        return false;
    }

    if (SSL_CTX_use_PrivateKey_file(ctx_, keyFile.c_str(), SSL_FILETYPE_PEM) != 1) {
        LOG_ERROR("TLS: failed to load private key: " + keyFile);
        return false;
    }

    if (SSL_CTX_check_private_key(ctx_) != 1) {
        LOG_ERROR("TLS: private key does not match certificate");
        return false;
    }

    return true;
}

SSL_CTX* TlsContext::raw() const {
    return ctx_;
}



