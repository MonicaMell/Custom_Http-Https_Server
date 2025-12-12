#pragma once
#include "HttpRequest.h"
#include "HttpResponse.h"
#include <functional>

using Middleware = std::function<
    void(HttpRequest&, HttpResponse&, bool& next)
>;
