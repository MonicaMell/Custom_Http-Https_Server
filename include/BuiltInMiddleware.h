#pragma once
#include "Router.h"

namespace BuiltIn {
    Router::Middleware requestLogger();
    Router::Middleware responseTimer();
    Router::Middleware requireHeader(const std::string& headerName);
    Router::Middleware urlEncodedParser();
}