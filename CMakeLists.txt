cmake_minimum_required(VERSION 3.10)
project(MyHttpServer)

set(CMAKE_CXX_STANDARD 20)

include_directories(include)

add_executable(MyHttpServer
    src/main.cpp
    src/TcpServer.cpp
    src/Socket.cpp
    src/HttpParser.cpp
    src/HttpResponse.cpp
    src/MimeTypes.cpp
    src/FileServer.cpp
    src/ThreadPool.cpp
    src/Config.cpp
    src/Logger.cpp
    src/Metrics.cpp
    src/RateLimiter.cpp
    src/Router.cpp
    src/BuiltInMiddleware.cpp
    src/TlsContext.cpp
    src/TlsSocket.cpp
    src/TlsConnection.cpp
)

target_include_directories(MyHttpServer PUBLIC include)

set(OPENSSL_ROOT_DIR "/opt/homebrew/opt/openssl@3")
set(OPENSSL_INCLUDE_DIR "/opt/homebrew/opt/openssl@3/include")

find_package(OpenSSL REQUIRED)
target_link_libraries(MyHttpServer PRIVATE OpenSSL::SSL OpenSSL::Crypto)
