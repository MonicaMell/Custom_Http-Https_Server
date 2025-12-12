#include "Router.h"

void Router::use(Middleware mw) {
    globalMW_.push_back(std::move(mw));
}

void Router::get(const std::string& path, const std::vector<Middleware>& middleware, Handler handler) {
    Route r;
    r.middleware = middleware;
    r.handler = std::move(handler);
    getRoutes_[path] = std::move(r);
}

void Router::post(const std::string& path, const std::vector<Middleware>& middleware, Handler handler) {
    Route r;
    r.middleware = middleware;
    r.handler = std::move(handler);
    postRoutes_[path] = std::move(r);
}

HttpResponse Router::route(HttpRequest& req) {
    HttpResponse res;

    bool next = true;
    for (auto& mw : globalMW_) {
        mw(req, res, next);
        if (!next) return res;
    }

    Route* r = nullptr;

    if (req.method == HttpMethod::GET) {
        auto it = getRoutes_.find(req.path);
        if (it != getRoutes_.end()) r = &it->second;
    } else if (req.method == HttpMethod::POST) {
        auto it = postRoutes_.find(req.path);
        if (it != postRoutes_.end()) r = &it->second;
    }

    if (!r) {
        res.statusCode = 404;
        res.statusMessage = "Not Found";
        res.body = "404 Not Found";
        res.headers["Content-Type"] = "text/plain";
        return res;
    }

    for (auto& mw : r->middleware) {
        mw(req, res, next);
        if (!next) return res;
    }

    r->handler(req, res);
    return res;
}