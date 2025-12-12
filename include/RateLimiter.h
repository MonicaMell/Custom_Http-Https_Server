#pragma once
#include <string>
#include <unordered_map>
#include <mutex>
#include <chrono>

class RateLimiter {
public:
    RateLimiter(int rps = 20, int burst = 40);

    bool allow(const std::string& ip);

private:
    struct Bucket {
        double tokens = 0.0;
        std::chrono::steady_clock::time_point last;
    };

    void cleanupIfNeeded();

    int rps_;
    int burst_;

    std::unordered_map<std::string, Bucket> buckets_;
    std::mutex mtx_;

    std::chrono::steady_clock::time_point lastCleanup_;
};
