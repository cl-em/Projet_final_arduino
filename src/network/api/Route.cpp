#ifdef ARDUINO

#include "Route.h"

Route::Route(const String& path,
             HTTPMethod method,
             const RouteHandler& handler,
             const String& description)
    : path_(path),
      method_(method),
      handler_(handler),
      description_(description) {}

String Route::getMethodString() const {
    switch (method_) {
        case HTTP_GET:     return "GET";
        case HTTP_POST:    return "POST";
        case HTTP_PUT:     return "PUT";
        case HTTP_DELETE:  return "DELETE";
        case HTTP_PATCH:   return "PATCH";
        case HTTP_OPTIONS: return "OPTIONS";
        default:           return "UNKNOWN";
    }
}

#endif // ARDUINO
