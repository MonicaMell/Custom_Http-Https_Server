#pragma once
#include <atomic>
#include <string>
#include <chrono>

class Metrics {
public:
    static Metrics& instance();

    void onRequestStart();
    void onRequestEnd(int statusCode);

    std::string toJson() const;
    std::string toHtml() const;

private:
    Metrics();

    std::atomic<uint64_t> totalRequests_;
    std::atomic<uint64_t> activeConnections_;
    std::atomic<uint64_t> notFoundCount_;
    std::atomic<uint64_t> serverErrorCount_;

    // RPS calculation
    std::atomic<uint64_t> requestsThisSecond_;
    std::atomic<uint64_t> lastSecondRps_;
    std::chrono::time_point<std::chrono::steady_clock> lastTick_;
};

