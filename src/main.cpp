#include "TcpServer.h"
#include "Config.h"
#include "Logger.h"
#include <csignal>
#include <iostream>
#include <atomic>
#include <cstdlib>

static TcpServer* g_server = nullptr;
static std::atomic<bool> g_shutdownRequested{false};

void handleSig(int) {
    bool first = !g_shutdownRequested.exchange(true);
    if (first) {
        LOG_WARN("Signal received. Initiating graceful shutdown...");
        if (g_server) {
            g_server->stop();
        }
    } else {
        LOG_ERROR("Second interrupt received. Forcing immediate exit.");
        std::_Exit(1);
    }
}

int main(int argc, char** argv) {
    // -------------------------------
    // Load Configuration
    // -------------------------------
    Config cfgFromFile = Config::loadFromFile("../config/server.conf");
    Config cfgFromArgs = Config::fromArgs(argc, argv);

    Config cfg = cfgFromFile;

    // CLI overrides
    if (cfgFromArgs.port != 8080) cfg.port = cfgFromArgs.port;
    if (cfgFromArgs.threads != 4) cfg.threads = cfgFromArgs.threads;
    if (cfgFromArgs.staticRoot != "static") cfg.staticRoot = cfgFromArgs.staticRoot;
    if (cfgFromArgs.logFile != "server.log") cfg.logFile = cfgFromArgs.logFile;

    // -------------------------------
    // Initialize Logger
    // -------------------------------
    Logger::instance().setLogFile(cfg.logFile);
    LOG_INFO("Logger initialized. Writing to: " + cfg.logFile);

    // -------------------------------
    // HTTPS sanity check (NEW)
    // -------------------------------
    if (cfg.httpsEnabled) {
        if (cfg.certFile.empty() || cfg.keyFile.empty()) {
            LOG_ERROR("HTTPS is enabled but certificate or key file is missing");
            LOG_ERROR("certFile=" + cfg.certFile);
            LOG_ERROR("keyFile=" + cfg.keyFile);
            return 1;
        }
    }

    // -------------------------------
    // Log configuration
    // -------------------------------
    LOG_INFO("Configuration loaded:");
    LOG_INFO("  port=" + std::to_string(cfg.port));
    LOG_INFO("  threads=" + std::to_string(cfg.threads));
    LOG_INFO("  static_root=" + cfg.staticRoot);
    LOG_INFO("  log_file=" + cfg.logFile);

    LOG_INFO("HTTPS:");
    LOG_INFO("  enabled=" + std::string(cfg.httpsEnabled ? "true" : "false"));
    LOG_INFO("  port=" + std::to_string(cfg.httpsPort));
    LOG_INFO("  cert=" + cfg.certFile);
    LOG_INFO("  key=" + cfg.keyFile);
    LOG_INFO("  redirect=" + std::string(cfg.redirectHttpToHttps ? "true" : "false"));
    

    std::cout << "[Main] Final config:\n";
    std::cout << "  port=" << cfg.port << "\n";
    std::cout << "  threads=" << cfg.threads << "\n";
    std::cout << "  static_root=" << cfg.staticRoot << "\n";
    std::cout << "  log_file=" << cfg.logFile << "\n";

    // -------------------------------
    // Start Server
    // -------------------------------
    TcpServer server(cfg);
    g_server = &server;

    LOG_INFO("Starting server...");

    std::signal(SIGINT, handleSig);
    std::signal(SIGTERM, handleSig);

    server.start();

    LOG_INFO("Server stopped. Exiting main().");
    std::cout << "[Main] Server stopped. Exiting main().\n";

    return 0;
}
