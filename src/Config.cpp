#include "Config.h"
#include "Logger.h"

#include <fstream>
#include <string>

Config Config::loadFromFile(const std::string& path) {
    Config cfg;

    std::ifstream file(path);
    if (!file.is_open()) {
        LOG_WARN("Config file not found at " + path + " — using defaults.");
        return cfg;
    }

    LOG_INFO("Loading configuration from file: " + path);

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;

        std::size_t pos = line.find('=');
        if (pos == std::string::npos) {
            LOG_WARN("Ignoring malformed config line: " + line);
            continue;
        }

        std::string key = line.substr(0, pos);
        std::string val = line.substr(pos + 1);

        if (key == "port") cfg.port = std::stoi(val);
        else if (key == "threads") cfg.threads = std::stoi(val);
        else if (key == "static_root") cfg.staticRoot = val;
        else if (key == "log_file") cfg.logFile = val;

        else if (key == "max_header_bytes") cfg.maxHeaderBytes = static_cast<std::size_t>(std::stoll(val));
        else if (key == "max_body_bytes") cfg.maxBodyBytes = static_cast<std::size_t>(std::stoll(val));
        else if (key == "read_timeout_ms") cfg.readTimeoutMs = std::stoi(val);

        else if (key == "rate_rps") cfg.rateRps = std::stoi(val);
        else if (key == "rate_burst") cfg.rateBurst = std::stoi(val);

        else if (key == "https_enabled") cfg.httpsEnabled = (val == "true");

        else if (key == "https_port") cfg.httpsPort = std::stoi(val);

        else if (key == "cert_file") cfg.certFile = val;

        else if (key == "key_file") cfg.keyFile = val;

        else if (key == "redirect_http_to_https") cfg.redirectHttpToHttps = (val == "true");

        else LOG_WARN("Unknown config key ignored: " + key);
    }

    return cfg;
}

Config Config::fromArgs(int argc, char** argv) {
    Config cfg;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];

        if (arg == "--port" && i + 1 < argc) cfg.port = std::stoi(argv[++i]);
        else if (arg == "--threads" && i + 1 < argc) cfg.threads = std::stoi(argv[++i]);
        else if (arg == "--static" && i + 1 < argc) cfg.staticRoot = argv[++i];
        else if (arg == "--log" && i + 1 < argc) cfg.logFile = argv[++i];

        else if (arg == "--max-header" && i + 1 < argc) cfg.maxHeaderBytes = static_cast<std::size_t>(std::stoll(argv[++i]));
        else if (arg == "--max-body" && i + 1 < argc) cfg.maxBodyBytes = static_cast<std::size_t>(std::stoll(argv[++i]));
        else if (arg == "--timeout" && i + 1 < argc) cfg.readTimeoutMs = std::stoi(argv[++i]);

        else if (arg == "--rps" && i + 1 < argc) cfg.rateRps = std::stoi(argv[++i]);
        else if (arg == "--burst" && i + 1 < argc) cfg.rateBurst = std::stoi(argv[++i]);

        else if (arg == "--https") cfg.httpsEnabled = true;

        else if (arg == "--https-port" && i + 1 < argc) cfg.httpsPort = std::stoi(argv[++i]);

        else if (arg == "--cert" && i + 1 < argc) cfg.certFile = argv[++i];

        else if (arg == "--key" && i + 1 < argc) cfg.keyFile = argv[++i];

        else if (arg == "--redirect-https") cfg.redirectHttpToHttps = true;

        else LOG_WARN("Unknown CLI argument ignored: " + arg);
    }

    return cfg;
}
