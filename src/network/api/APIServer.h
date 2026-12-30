#ifndef API_SERVER_H
#define API_SERVER_H

#ifdef ARDUINO
#include <WebServer.h>
#include <vector>
#include "HandlerList.h"
#include "Route.h"

class APIServer {
private:
    WebServer server_;
    HandlerList* handlers_;

    bool pathExistsWithOtherMethod(const String& path) const;

public:
    explicit APIServer(int port, HandlerList* handlers);

    void begin();
    void handleClient();
    void printEndpoints() const;
};

#endif // ARDUINO
#endif // API_SERVER_H
