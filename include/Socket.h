#pragma once
#include <string>
#include <cstddef>

struct HttpReadResult {
    bool ok = false;
    std::string data;
    int status = 400;
    std::string message = "Bad Request";
};

class Socket {
public:

    struct ReadSomeResult {
        bool ok;
        bool eof;
        int status;
        std::string message;
        std::string data;
    };

    static int createServerSocket(int port);
    static int acceptConnection(int serverFd);
    static std::string readAll(int fd);
    static void writeAll(int fd, const std::string& data);

    static ReadSomeResult readSome(int fd, int timeoutMs);

    static HttpReadResult readHttpRequest(int fd,
                                          std::size_t maxHeaderBytes,
                                          std::size_t maxBodyBytes,
                                          int timeoutMs);
};
