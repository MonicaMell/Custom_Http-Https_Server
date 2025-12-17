
# MyHttpServer — Custom HTTP/HTTPS Server in C++

## Overview

**MyHttpServer** is a custom-built **HTTP/1.1 and HTTPS server implemented in C++**, developed as an academic systems programming project.

The goal of this project is to demonstrate a deep understanding of:

- Network programming
- Concurrency and synchronization
- HTTP protocol semantics
- TLS/HTTPS integration
- Modular server architecture

The server is implemented **from scratch**, without using high-level web frameworks, and supports both **plain TCP (HTTP)** and **TLS-encrypted (HTTPS)** connections.

---

## Key Features

### Core Networking
- TCP-based server using POSIX sockets
- Non-blocking I/O with `select()`
- Graceful shutdown via signal handling
- IPv4 support

### HTTP Functionality
- HTTP/1.1 request parsing
- Support for GET and POST methods
- Proper handling of headers and request bodies
- Static file serving
- Custom routing system
- Correct status codes and responses

### Middleware System
- Global and per-route middleware support
- Built-in middleware:
  - Request logging
  - Response timing
  - Header-based authorization
  - URL-encoded form parsing
- Middleware chaining with early termination

### HTTPS / TLS Support
- TLS 1.2+ support using OpenSSL
- Certificate and private key loading
- Secure TLS handshake handling
- Optional HTTP → HTTPS redirection
- Unified request handling for HTTP and HTTPS

### Concurrency & Performance
- Thread pool for request handling
- Rate limiting per client IP (token bucket)
- Request timeouts
- Runtime metrics collection

### Monitoring
- `/metrics.json` endpoint for JSON metrics
- `/dashboard` endpoint for HTML-based monitoring

---

## Project Structure

```text
MyHttpServer/
├── src/
│   ├── main.cpp
│   ├── TcpServer.cpp / TcpServer.h
│   ├── Socket.cpp / Socket.h
│   ├── HttpParser.cpp / HttpParser.h
│   ├── HttpRequest.h
│   ├── HttpResponse.cpp / HttpResponse.h
│   ├── Router.cpp / Router.h
│   ├── BuiltInMiddleware.cpp / BuiltInMiddleware.h
│   ├── ThreadPool.cpp / ThreadPool.h
│   ├── RateLimiter.cpp / RateLimiter.h
│   ├── Metrics.cpp / Metrics.h
│   ├── TlsContext.cpp / TlsContext.h
│   ├── TlsConnection.cpp / TlsConnection.h
│   └── FileServer.cpp / FileServer.h
│
├── static/
│   ├── index.html
│   ├── 403.html
│   ├── 404.html
│   └── 500.html
│
├── config/
│   └── server.conf
│
├── CMakeLists.txt
├── README.md
└── build/
````

---

## Configuration

The server is configured using a configuration file:

```
config/server.conf
```

### Example Configuration

```ini
port=8080
threads=4
static_root=static

https_enabled=true
https_port=8443
cert_file=cert.pem
key_file=key.pem

redirect_http_to_https=false

max_header_bytes=16384
max_body_bytes=1048576
read_timeout_ms=5000

rate_rps=20
rate_burst=40
```

---

## Building the Project

### Requirements

* C++17 or newer compiler
* CMake (≥ 3.10)
* OpenSSL (for HTTPS support)

### Build Steps

```bash
mkdir build
cd build
cmake ..
make
```

---

## Running the Server

From the `build` directory:

```bash
./MyHttpServer
```

---

## Testing the Server

### HTTP Request

```bash
curl http://localhost:8080/hello -H "X-Auth: 1"
```

### HTTPS Request

```bash
curl -k https://localhost:8443/hello -H "X-Auth: 1"
```

### Static File

```bash
curl http://localhost:8080/index.html
```

### Metrics Endpoint

```bash
curl http://localhost:8080/metrics.json
```

---

## Example Response

```text
HTTP/1.1 200 OK
Connection: keep-alive
Content-Type: text/plain
Content-Length: 22

Hello from GET /hello!
```

---

## Design Goals

* Minimal external dependencies
* Clear separation of responsibilities
* Protocol correctness over shortcuts
* Educational focus on low-level systems concepts
* Extensible architecture for future features

---

## Future Improvements

* Chunked Transfer Encoding
* HTTP/2 support
* WebSocket support
* Session management
* Advanced logging and tracing
* Load testing and benchmarking tools

---

## Authors

This project was developed by:

* **Monika Melkonyan** — Architecture, core server logic, HTTP design
* **Ogannes Mkrtchian** — TLS integration, concurrency, performance features

---

## Academic Note

This project was developed as part of a university-level computer science course, with emphasis on:

* Network programming
* Operating systems concepts
* Concurrent systems
* Secure communication protocols

```
