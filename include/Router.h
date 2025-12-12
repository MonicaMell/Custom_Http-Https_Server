#pragma once
#include "HttpRequest.h"
#include "HttpResponse.h"
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

class Router {
public:
    using Middleware = std::function<void(HttpRequest&, HttpResponse&, bool&)>;
    using Handler    = std::function<void(HttpRequest&, HttpResponse&)>;

    void use(Middleware mw);

    void get(const std::string& path, const std::vector<Middleware>& middleware, Handler handler);
    void post(const std::string& path, const std::vector<Middleware>& middleware, Handler handler);

    HttpResponse route(HttpRequest& req);

private:
    struct Route {
        std::vector<Middleware> middleware;
        Handler handler;
    };

    std::vector<Middleware> globalMW_;
    std::unordered_map<std::string, Route> getRoutes_;
    std::unordered_map<std::string, Route> postRoutes_;
};