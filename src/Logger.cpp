#include "Logger.h"
#include <iostream>
#include <ctime>

Logger& Logger::instance() {
    static Logger inst;
    return inst;
}

void Logger::setLogFile(const std::string& path) {
    std::lock_guard<std::mutex> lock(mtx_);
    if (file_.is_open()) file_.close();
    file_.open(path, std::ios::app);
}

void Logger::log(LogLevel level, const std::string& message) {
    std::lock_guard<std::mutex> lock(mtx_);

    const char* levelStr =
        (level == LogLevel::INFO  ? "INFO" :
         level == LogLevel::WARN  ? "WARN" :
                                    "ERROR");

    std::time_t t = std::time(nullptr);

    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", std::localtime(&t));

    std::string formatted = "[" + std::string(buf) + "] [" + levelStr + "] " + message;

    // Print to console
    std::cout << formatted << std::endl;

    // Print to log file
    if (file_.is_open()) {
        file_ << formatted << std::endl;
    }
}