#pragma once
#include <atomic>
#include <string>
#include <cstddef>
#include "Config.h"
#include "RateLimiter.h"

#include "TlsContext.h"


class TcpServer {
public:
    explicit TcpServer(const Config& cfg);
    void start();
    void stop();

private:
    void wakeupSelect();

    int port_;
    int serverFd_;
    int wakeupReadFd_;
    int wakeupFd_;
    std::atomic<bool> running_;

    std::string staticRoot_;
    int threadCount_;

    std::size_t maxHeaderBytes_;
    std::size_t maxBodyBytes_;
    int readTimeoutMs_;

    int httpsFd_ = -1;
    int httpsPort_ = 8443;
    bool httpsEnabled_ = false;
    bool redirectHttpToHttps_ = false;
    TlsContext tls_;

    RateLimiter limiter_;
};
