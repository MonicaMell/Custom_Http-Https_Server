#include "Metrics.h"
#include <sstream>

Metrics& Metrics::instance() {
    static Metrics m;
    return m;
}

Metrics::Metrics()
    : totalRequests_(0),
      activeConnections_(0),
      notFoundCount_(0),
      serverErrorCount_(0),
      requestsThisSecond_(0),
      lastSecondRps_(0),
      lastTick_(std::chrono::steady_clock::now())
{}

void Metrics::onRequestStart() {
    totalRequests_++;
    activeConnections_++;
    requestsThisSecond_++;

    auto now = std::chrono::steady_clock::now();
    auto diff = std::chrono::duration_cast<std::chrono::seconds>(now - lastTick_);

    if (diff.count() >= 1) {
        lastSecondRps_ = requestsThisSecond_.exchange(0);
        lastTick_ = now;
    }
}

void Metrics::onRequestEnd(int statusCode) {
    activeConnections_--;

    if (statusCode == 404)
        notFoundCount_++;

    if (statusCode >= 500)
        serverErrorCount_++;
}

std::string Metrics::toJson() const {
    std::ostringstream out;
    out << "{\n";
    out << "  \"total_requests\": " << totalRequests_.load() << ",\n";
    out << "  \"requests_per_second\": " << lastSecondRps_.load() << ",\n";
    out << "  \"active_connections\": " << activeConnections_.load() << ",\n";
    out << "  \"not_found\": " << notFoundCount_.load() << ",\n";
    out << "  \"server_errors\": " << serverErrorCount_.load() << "\n";
    out << "}";
    return out.str();
}

std::string Metrics::toHtml() const {
    std::ostringstream out;
    out <<
R"(<!DOCTYPE html>
<html>
<head>
<title>Server Dashboard</title>
<style>
body {
    font-family: Arial, sans-serif;
    background: #0f172a;
    color: #e5e7eb;
}
.container {
    max-width: 700px;
    margin: 50px auto;
    background: #020617;
    padding: 30px;
    border-radius: 12px;
    box-shadow: 0 0 20px rgba(0,0,0,0.6);
}
h1 {
    text-align: center;
    margin-bottom: 30px;
}
.metric {
    display: flex;
    justify-content: space-between;
    padding: 12px 0;
    border-bottom: 1px solid #1e293b;
}
.metric:last-child {
    border-bottom: none;
}
.label {
    color: #93c5fd;
}
.value {
    font-weight: bold;
}
</style>
</head>
<body>
<div class="container">
<h1>Server Metrics</h1>
<div class="metric"><span class="label">Total Requests</span><span class="value">)"
        << totalRequests_.load() << R"(</span></div>
<div class="metric"><span class="label">Requests / Second</span><span class="value">)"
        << lastSecondRps_.load() << R"(</span></div>
<div class="metric"><span class="label">Active Connections</span><span class="value">)"
        << activeConnections_.load() << R"(</span></div>
<div class="metric"><span class="label">404 Not Found</span><span class="value">)"
        << notFoundCount_.load() << R"(</span></div>
<div class="metric"><span class="label">500 Errors</span><span class="value">)"
        << serverErrorCount_.load() << R"(</span></div>
</div>
</body>
</html>)";

    return out.str();
}
