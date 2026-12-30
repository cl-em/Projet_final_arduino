#ifndef ROUTE_H
#define ROUTE_H

#ifdef ARDUINO
#include <Arduino.h>
#include <WebServer.h>
#include <functional>

using RouteHandler = std::function<void(WebServer&)>;

class Route {
private:
    String path_;
    HTTPMethod method_;
    RouteHandler handler_;
    String description_;

public:
    Route(const String& path,
          HTTPMethod method,
          const RouteHandler& handler,
          const String& description = "");

    const String& getPath() const { return path_; }
    HTTPMethod getMethod() const { return method_; }
    const RouteHandler& getHandler() const { return handler_; }
    const String& getDescription() const { return description_; }
    String getMethodString() const;
};

#endif // ARDUINO
#endif // ROUTE_H
