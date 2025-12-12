#pragma once
#include <string>
#include <fstream>
#include <mutex>

enum class LogLevel {
    INFO,
    WARN,
    ERROR
};

class Logger {
public:
    static Logger& instance();

    void setLogFile(const std::string& path);
    void log(LogLevel level, const std::string& message);

private:
    Logger() = default;

    std::ofstream file_;
    std::mutex mtx_;
};

#define LOG_INFO(msg)  Logger::instance().log(LogLevel::INFO, msg)
#define LOG_WARN(msg)  Logger::instance().log(LogLevel::WARN, msg)
#define LOG_ERROR(msg) Logger::instance().log(LogLevel::ERROR, msg)