#ifndef HANDLER_LIST_H
#define HANDLER_LIST_H

#ifdef ARDUINO
#include <WebServer.h>
#include <vector>
#include "Route.h"

class HandlerList {
private:
    std::vector<Route> routes_;

    void addRoute(const Route& route);
    static void handleLedCommandBody(WebServer& server);
    static void handleThresholdUpsert(WebServer& server);

public:
    HandlerList();

    const std::vector<Route>& getRoutes() const { return routes_; }

    static void sendJsonResponse(WebServer& server, int statusCode, const String& jsonBody);
    static void sendCorsPreflight(WebServer& server);

    static void handleAllSensors(WebServer& server);
    static void handleSingleSensor(WebServer& server, int sensorId, bool wrapInArray = false);
    static void handleMultipleSensors(WebServer& server, const String& idsCsv);
    static void handleSensorHistory(WebServer& server, int sensorId);
};

#endif // ARDUINO
#endif // HANDLER_LIST_H
