#include "MimeTypes.h"

std::string MimeTypes::getMimeType(const std::string& path) {
    if (path.size() >= 5 && (path.ends_with(".html") || path.ends_with(".htm")))
        return "text/html";
    if (path.ends_with(".css"))
        return "text/css";
    if (path.ends_with(".js"))
        return "application/javascript";
    if (path.ends_with(".png"))
        return "image/png";
    if (path.ends_with(".jpg") || path.ends_with(".jpeg"))
        return "image/jpeg";
    if (path.ends_with(".gif"))
        return "image/gif";
    if (path.ends_with(".json"))
        return "application/json";
    if (path.ends_with(".txt"))
        return "text/plain";

    return "application/octet-stream";
}
