#ifdef ARDUINO

#include "APIServer.h"
#include "JsonSerializers.h"
#include "../../utils/StringUtils.h"

#include <set>

APIServer::APIServer(int port, HandlerList* handlers)
    : server_(port),
      handlers_(handlers) {}

bool APIServer::pathExistsWithOtherMethod(const String& path) const {
    if (!handlers_) return false;
    for (const Route& r : handlers_->getRoutes()) {
        if (r.getPath() == path) {
            return true;
        }
    }
    return false;
}

void APIServer::begin() {
    if (!handlers_) {
        return;
    }

    std::set<String> registeredOptionsPaths;

    for (const Route& route : handlers_->getRoutes()) {
        const auto handler = route.getHandler();
        server_.on(route.getPath(), route.getMethod(), [this, handler]() {
            handler(this->server_);
        });

        // Enregistrer automatiquement OPTIONS sur chaque chemin pour les preflights CORS (Annexe §4.1)
        if (registeredOptionsPaths.find(route.getPath()) == registeredOptionsPaths.end()) {
            registeredOptionsPaths.insert(route.getPath());
            server_.on(route.getPath(), HTTP_OPTIONS, [this]() {
                HandlerList::sendCorsPreflight(this->server_);
            });
        }
    }

    // Routeur dynamique pour les routes parametrees (/api/sensors/{id}, /api/sensors/{id}/history),
    // les preflights OPTIONS globaux et les erreurs JSON 400 / 404 / 405 propres (jamais de HTML/texte brut)
    server_.onNotFound([this]() {
        if (server_.method() == HTTP_OPTIONS) {
            HandlerList::sendCorsPreflight(server_);
            return;
        }

        const String uri = server_.uri();
        const DynamicRouteMatch match = StringUtils::matchSensorRoute(uri.c_str());

        if (match.type == DynamicRouteType::InvalidSensorId) {
            HandlerList::sendJsonResponse(
                server_,
                400,
                JsonSerializers::makeErrorJson(400, "invalid_sensor_id", "Identifiant de capteur invalide dans l'URL (entier positif attendu)."));
            return;
        }

        if (match.type == DynamicRouteType::SensorDetail) {
            if (server_.method() != HTTP_GET) {
                HandlerList::sendJsonResponse(
                    server_,
                    405,
                    JsonSerializers::makeErrorJson(405, "method_not_allowed", "Methode HTTP non autorisee sur cette ressource (GET attendu)."));
                return;
            }
            HandlerList::handleSingleSensor(server_, match.sensorId, false);
            return;
        }

        if (match.type == DynamicRouteType::SensorHistory) {
            if (server_.method() != HTTP_GET) {
                HandlerList::sendJsonResponse(
                    server_,
                    405,
                    JsonSerializers::makeErrorJson(405, "method_not_allowed", "Methode HTTP non autorisee sur l'historique (GET attendu)."));
                return;
            }
            HandlerList::handleSensorHistory(server_, match.sensorId);
            return;
        }

        if (pathExistsWithOtherMethod(uri)) {
            HandlerList::sendJsonResponse(
                server_,
                405,
                JsonSerializers::makeErrorJson(405, "method_not_allowed", "Methode HTTP non supportee pour cette route."));
            return;
        }

        HandlerList::sendJsonResponse(
            server_,
            404,
            JsonSerializers::makeErrorJson(404, "not_found", "Route API introuvable. Consultez GET /api/info."));
    });

    server_.begin();
    printEndpoints();
}

void APIServer::handleClient() {
    server_.handleClient();
}

void APIServer::printEndpoints() const {
    if (!handlers_) return;
    Serial.println("\n================ API REST (CORS actif) ================");
    for (const Route& r : handlers_->getRoutes()) {
        Serial.printf("  %-6s %-20s %s\n",
                      r.getMethodString().c_str(),
                      r.getPath().c_str(),
                      r.getDescription().c_str());
    }
    Serial.println("  GET    /api/sensors/{id}         Detail d'un capteur");
    Serial.println("  GET    /api/sensors/{id}/history Historique circulaire");
    Serial.println("  OPTIONS *                        Preflight CORS (204)");
    Serial.println("=======================================================\n");
}

#endif // ARDUINO
