#pragma once
#include <string>
#include <cstddef>

struct Config {
    int port = 8080;
    int threads = 4;
    std::string staticRoot = "static";
    std::string logFile = "server.log";

    bool httpsEnabled = false;
    int httpsPort = 8443;
    std::string certFile = "cert.pem";
    std::string keyFile  = "key.pem";
    bool redirectHttpToHttps = false;


    std::size_t maxHeaderBytes = 16 * 1024;     // 16 KB
    std::size_t maxBodyBytes   = 1 * 1024 * 1024; // 1 MB
    int readTimeoutMs          = 5000;          // 5 seconds

    int rateRps   = 20;   // 20 requests/sec per IP
    int rateBurst = 40;   // burst tokens

    static Config loadFromFile(const std::string& path);
    static Config fromArgs(int argc, char** argv);
};
