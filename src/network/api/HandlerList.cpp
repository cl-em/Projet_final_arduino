#ifdef ARDUINO

#include "HandlerList.h"
#include "JsonSerializers.h"
#include "../../config/config.h"
#include "../../domain/ThresholdValidator.h"
#include "../../services/output/LedService.h"
#include "../../services/sensors/SensorManager.h"
#include "../../services/time/ClockService.h"
#include "../../utils/StringUtils.h"
#include "../wifi/WiFiManagerService.h"

#include <ArduinoJson.h>
#include <ESP.h>

void HandlerList::sendJsonResponse(WebServer& server, int statusCode, const String& jsonBody) {
    // En-tetes CORS indispensables pour Flutter Web (Annexe §4.1) - une seule valeur par en-tete
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.sendHeader("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
    server.sendHeader("Access-Control-Allow-Headers", "Content-Type, Accept, Origin, X-Requested-With");
    server.sendHeader("Access-Control-Max-Age", "86400");
    server.send(statusCode, "application/json; charset=utf-8", jsonBody);
}

void HandlerList::sendCorsPreflight(WebServer& server) {
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.sendHeader("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
    server.sendHeader("Access-Control-Allow-Headers", "Content-Type, Accept, Origin, X-Requested-With");
    server.sendHeader("Access-Control-Max-Age", "86400");
    server.send(204, "text/plain; charset=utf-8", "");
}

void HandlerList::addRoute(const Route& route) {
    routes_.push_back(route);
}

HandlerList::HandlerList() {
    // ========================================================================
    // 1. Decouverte & metadonnees de la carte (GET /api/info & GET /help)
    // ========================================================================
    auto infoHandler = [this](WebServer& server) {
        DynamicJsonDocument doc(4096);
        const auto* clock = ClockService::getInstance();
        const auto* wifi = WiFiManagerService::getInstance();

        doc["name"] = FIRMWARE_NAME;
        doc["version"] = FIRMWARE_VERSION;
        doc["board"] = "LilyGO TTGO T-Display (ESP32)";
        doc["hostname"] = String(MDNS_HOSTNAME) + ".local";
        doc["network_mode"] = wifi->modeString();
        doc["ssid"] = String(wifi->ssid().c_str());
        doc["ip"] = String(wifi->ipAddress().c_str());
        doc["rssi_dbm"] = wifi->rssi();
        doc["free_heap_bytes"] = ESP.getFreeHeap();

        JsonSerializers::writeClockObject(doc.createNestedObject("clock"), *clock);

        JsonArray routesArr = doc.createNestedArray("routes");
        for (const Route& r : routes_) {
            JsonObject ro = routesArr.createNestedObject();
            ro["method"] = r.getMethodString();
            ro["path"] = r.getPath();
            ro["description"] = r.getDescription();
        }
        // Ajouter les routes dynamiques parametrees dans l'auto-documentation
        {
            JsonObject r1 = routesArr.createNestedObject();
            r1["method"] = "GET";
            r1["path"] = "/api/sensors/{id}";
            r1["description"] = "Detail, bornes, validite et statistiques d'un capteur specifique";

            JsonObject r2 = routesArr.createNestedObject();
            r2["method"] = "GET";
            r2["path"] = "/api/sensors/{id}/history";
            r2["description"] = "Historique circulaire autonome des mesures d'un capteur (Bonus G1)";
        }

        String out;
        serializeJson(doc, out);
        sendJsonResponse(server, 200, out);
    };

    addRoute(Route("/api/info", HTTP_GET, infoHandler, "Informations systeme, reseau, horloge et catalogue des routes"));
    addRoute(Route("/help", HTTP_GET, infoHandler, "Alias d'auto-documentation des routes de l'API"));

    // ========================================================================
    // 2. Capteurs : liste et filtrage (GET /api/sensors & GET /sensor)
    // ========================================================================
    auto sensorsQueryHandler = [](WebServer& server) {
        if (server.hasArg("id")) {
            int parsedId = -1;
            if (!StringUtils::parseStrictInt(server.arg("id").c_str(), parsedId) || parsedId < 0) {
                sendJsonResponse(server,
                                 400,
                                 JsonSerializers::makeErrorJson(400, "invalid_sensor_id", "Parametre 'id' invalide (entier positif attendu)."));
                return;
            }
            handleSingleSensor(server, parsedId, server.uri() == "/sensor");
            return;
        }
        if (server.hasArg("ids")) {
            handleMultipleSensors(server, server.arg("ids"));
            return;
        }
        handleAllSensors(server);
    };

    addRoute(Route("/api/sensors", HTTP_GET, sensorsQueryHandler, "Liste tous les capteurs connectes avec mesures datees et validite"));
    addRoute(Route("/sensor", HTTP_GET, sensorsQueryHandler, "Alias compatible de lecture du ou des capteurs (?id=N ou ?ids=0,1)"));

    // ========================================================================
    // 3. LED : lecture et commandes (GET/PUT /api/led, POST /api/led/on|off|toggle)
    // ========================================================================
    auto ledGetHandler = [](WebServer& server) {
        StaticJsonDocument<512> doc;
        JsonSerializers::writeLedObject(doc.to<JsonObject>(),
                                        *LedService::getInstance(),
                                        *ClockService::getInstance());
        String out;
        serializeJson(doc, out);
        sendJsonResponse(server, 200, out);
    };

    auto ledOnHandler = [](WebServer& server) {
        LedService::getInstance()->turnOn(LedChangeSource::Api);
        StaticJsonDocument<512> doc;
        JsonSerializers::writeLedObject(doc.to<JsonObject>(),
                                        *LedService::getInstance(),
                                        *ClockService::getInstance());
        String out;
        serializeJson(doc, out);
        sendJsonResponse(server, 200, out);
    };

    auto ledOffHandler = [](WebServer& server) {
        LedService::getInstance()->turnOff(LedChangeSource::Api);
        StaticJsonDocument<512> doc;
        JsonSerializers::writeLedObject(doc.to<JsonObject>(),
                                        *LedService::getInstance(),
                                        *ClockService::getInstance());
        String out;
        serializeJson(doc, out);
        sendJsonResponse(server, 200, out);
    };

    auto ledToggleHandler = [](WebServer& server) {
        LedService::getInstance()->toggle(LedChangeSource::Api);
        StaticJsonDocument<512> doc;
        JsonSerializers::writeLedObject(doc.to<JsonObject>(),
                                        *LedService::getInstance(),
                                        *ClockService::getInstance());
        String out;
        serializeJson(doc, out);
        sendJsonResponse(server, 200, out);
    };

    addRoute(Route("/api/led", HTTP_GET, ledGetHandler, "Lit l'etat actuel et le mode (manual/auto) de la LED"));
    addRoute(Route("/api/led", HTTP_PUT, handleLedCommandBody, "Commande idempotente de la LED via corps JSON {\"on\": true|false}"));
    addRoute(Route("/api/led", HTTP_POST, handleLedCommandBody, "Commande la LED via corps JSON {\"action\": \"on\"|\"off\"|\"toggle\"}"));
    addRoute(Route("/api/led/on", HTTP_POST, ledOnHandler, "Allume la LED (idempotent, bascule en mode manuel) et renvoie l'etat confirme"));
    addRoute(Route("/api/led/off", HTTP_POST, ledOffHandler, "Eteint la LED (idempotent, bascule en mode manuel) et renvoie l'etat confirme"));
    addRoute(Route("/api/led/toggle", HTTP_POST, ledToggleHandler, "Inverse l'etat de la LED (non idempotent) et renvoie l'etat confirme"));

    // Alias compatibles avec l'ancien projet
    addRoute(Route("/led", HTTP_GET, ledGetHandler, "Alias compatible de lecture de l'etat de la LED"));
    addRoute(Route("/led/on", HTTP_POST, ledOnHandler, "Alias compatible pour allumer la LED"));
    addRoute(Route("/led/off", HTTP_POST, ledOffHandler, "Alias compatible pour eteindre la LED"));
    addRoute(Route("/led/toggle", HTTP_POST, ledToggleHandler, "Alias compatible pour inverser la LED"));

    // ========================================================================
    // 4. Seuil automatique (GET/PUT/POST/DELETE /api/threshold & /led/threshold)
    // ========================================================================
    auto thresholdGetHandler = [](WebServer& server) {
        StaticJsonDocument<512> doc;
        JsonSerializers::writeThresholdObject(doc.to<JsonObject>(),
                                              *LedService::getInstance(),
                                              *ClockService::getInstance());
        String out;
        serializeJson(doc, out);
        sendJsonResponse(server, 200, out);
    };

    auto thresholdDeleteHandler = [](WebServer& server) {
        LedService::getInstance()->clearThreshold();
        StaticJsonDocument<512> doc;
        JsonSerializers::writeThresholdObject(doc.to<JsonObject>(),
                                              *LedService::getInstance(),
                                              *ClockService::getInstance());
        String out;
        serializeJson(doc, out);
        sendJsonResponse(server, 200, out);
    };

    addRoute(Route("/api/threshold", HTTP_GET, thresholdGetHandler, "Lit la configuration courante du seuil automatique"));
    addRoute(Route("/api/threshold", HTTP_PUT, handleThresholdUpsert, "Configure et valide un seuil de declenchement automatique"));
    addRoute(Route("/api/threshold", HTTP_POST, handleThresholdUpsert, "Configure et valide un seuil de declenchement automatique"));
    addRoute(Route("/api/threshold", HTTP_DELETE, thresholdDeleteHandler, "Desactive et supprime le seuil automatique (retour au mode manuel)"));

    addRoute(Route("/led/threshold", HTTP_GET, thresholdGetHandler, "Alias compatible de lecture du seuil"));
    addRoute(Route("/led/threshold", HTTP_POST, handleThresholdUpsert, "Alias compatible de configuration du seuil"));
    addRoute(Route("/led/threshold", HTTP_DELETE, thresholdDeleteHandler, "Alias compatible de suppression du seuil"));

    // ========================================================================
    // 5. Etat global atomique (GET /api/status & GET /status)
    // ========================================================================
    auto statusHandler = [](WebServer& server) {
        DynamicJsonDocument doc(3072);
        const auto* clock = ClockService::getInstance();
        const auto* ledSvc = LedService::getInstance();
        const auto* sensorMgr = SensorManager::getInstance();

        JsonSerializers::writeClockObject(doc.createNestedObject("clock"), *clock);
        JsonSerializers::writeLedObject(doc.createNestedObject("led"), *ledSvc, *clock);
        JsonSerializers::writeThresholdObject(doc.createNestedObject("threshold"), *ledSvc, *clock);

        JsonArray sensorsArr = doc.createNestedArray("sensors");
        for (const SensorService* s : sensorMgr->getAllSensors()) {
            if (!s) continue;
            JsonSerializers::writeSensorObject(sensorsArr.createNestedObject(), *s, *clock, false);
        }

        String out;
        serializeJson(doc, out);
        sendJsonResponse(server, 200, out);
    };

    addRoute(Route("/api/status", HTTP_GET, statusHandler, "Instantane complet atomique (horloge, capteurs, LED et seuil)"));
    addRoute(Route("/status", HTTP_GET, statusHandler, "Alias d'instantane global"));
}

void HandlerList::handleLedCommandBody(WebServer& server) {
    if (!server.hasArg("plain") || server.arg("plain").length() == 0) {
        sendJsonResponse(server,
                         400,
                         JsonSerializers::makeErrorJson(400, "missing_body", "Corps JSON requis (ex: {\"on\": true} ou {\"action\": \"toggle\"})."));
        return;
    }

    StaticJsonDocument<256> doc;
    const DeserializationError err = deserializeJson(doc, server.arg("plain"));
    if (err || !doc.is<JsonObject>()) {
        sendJsonResponse(server,
                         400,
                         JsonSerializers::makeErrorJson(400, "invalid_json", "Corps JSON mal forme."));
        return;
    }

    LedService* led = LedService::getInstance();

    if (doc.containsKey("on")) {
        if (!doc["on"].is<bool>()) {
            sendJsonResponse(server,
                             400,
                             JsonSerializers::makeErrorJson(400, "invalid_type", "Le champ 'on' doit etre un booleen (true ou false)."));
            return;
        }
        led->setManualState(doc["on"].as<bool>(), LedChangeSource::Api);
    } else if (doc.containsKey("action")) {
        if (!doc["action"].is<const char*>()) {
            sendJsonResponse(server,
                             400,
                             JsonSerializers::makeErrorJson(400, "invalid_type", "Le champ 'action' doit etre une chaine ('on', 'off', 'toggle')."));
            return;
        }
        const String action = String(doc["action"].as<const char*>());
        if (action.equalsIgnoreCase("on")) {
            led->turnOn(LedChangeSource::Api);
        } else if (action.equalsIgnoreCase("off")) {
            led->turnOff(LedChangeSource::Api);
        } else if (action.equalsIgnoreCase("toggle")) {
            led->toggle(LedChangeSource::Api);
        } else {
            sendJsonResponse(server,
                             400,
                             JsonSerializers::makeErrorJson(400, "invalid_action", "Action LED inconnue (attendu: 'on', 'off' ou 'toggle')."));
            return;
        }
    } else {
        sendJsonResponse(server,
                         400,
                         JsonSerializers::makeErrorJson(400, "missing_field", "Champ 'on' (booleen) ou 'action' ('on'|'off'|'toggle') requis."));
        return;
    }

    StaticJsonDocument<512> respDoc;
    JsonSerializers::writeLedObject(respDoc.to<JsonObject>(), *led, *ClockService::getInstance());
    String out;
    serializeJson(respDoc, out);
    sendJsonResponse(server, 200, out);
}

void HandlerList::handleThresholdUpsert(WebServer& server) {
    if (!server.hasArg("plain") || server.arg("plain").length() == 0) {
        sendJsonResponse(server,
                         400,
                         JsonSerializers::makeErrorJson(400, "missing_body", "Corps JSON requis pour configurer le seuil."));
        return;
    }

    StaticJsonDocument<512> doc;
    const DeserializationError err = deserializeJson(doc, server.arg("plain"));
    if (err || !doc.is<JsonObject>()) {
        sendJsonResponse(server,
                         400,
                         JsonSerializers::makeErrorJson(400, "invalid_json", "Corps JSON mal forme."));
        return;
    }

    // Permettre un simple basculement d'activation {"enabled": false|true} si un seuil est deja configure
    LedService* led = LedService::getInstance();
    if (doc.size() == 1 && doc.containsKey("enabled") && doc["enabled"].is<bool>()) {
        if (!led->setAutoModeEnabled(doc["enabled"].as<bool>())) {
            sendJsonResponse(server,
                             400,
                             JsonSerializers::makeErrorJson(400, "threshold_not_configured", "Aucun seuil n'est encore configure."));
            return;
        }
        StaticJsonDocument<512> respDoc;
        JsonSerializers::writeThresholdObject(respDoc.to<JsonObject>(), *led, *ClockService::getInstance());
        String out;
        serializeJson(respDoc, out);
        sendJsonResponse(server, 200, out);
        return;
    }

    // Extraction stricte de sensor_id (ou alias legacy 'sensor')
    const char* sensorKey = doc.containsKey("sensor_id") ? "sensor_id" : (doc.containsKey("sensor") ? "sensor" : nullptr);
    if (!sensorKey || !doc[sensorKey].is<int>()) {
        sendJsonResponse(server,
                         400,
                         JsonSerializers::makeErrorJson(400, "missing_or_invalid_sensor_id", "Le champ entier 'sensor_id' est requis."));
        return;
    }
    const int sensorId = doc[sensorKey].as<int>();

    // Extraction stricte de threshold (ou alias legacy 'val')
    const char* valKey = doc.containsKey("threshold") ? "threshold" : (doc.containsKey("val") ? "val" : nullptr);
    if (!valKey || (!doc[valKey].is<float>() && !doc[valKey].is<int>())) {
        sendJsonResponse(server,
                         400,
                         JsonSerializers::makeErrorJson(400, "missing_or_invalid_threshold", "Le champ numerique 'threshold' est requis."));
        return;
    }
    const float thresholdVal = doc[valKey].as<float>();

    // Extraction de condition ('gt' | 'lt' | 'cross', ou alias legacy 'mode' 0|1|2)
    std::string conditionStr;
    if (doc.containsKey("condition")) {
        if (!doc["condition"].is<const char*>()) {
            sendJsonResponse(server,
                             400,
                             JsonSerializers::makeErrorJson(400, "invalid_condition_type", "Le champ 'condition' doit etre une chaine ('gt', 'lt', 'cross')."));
            return;
        }
        conditionStr = doc["condition"].as<const char*>();
    } else if (doc.containsKey("mode")) {
        if (doc["mode"].is<int>()) {
            conditionStr = std::to_string(doc["mode"].as<int>());
        } else if (doc["mode"].is<const char*>()) {
            conditionStr = doc["mode"].as<const char*>();
        } else {
            sendJsonResponse(server,
                             400,
                             JsonSerializers::makeErrorJson(400, "invalid_condition_type", "Le champ 'mode' est invalide."));
            return;
        }
    } else {
        sendJsonResponse(server,
                         400,
                         JsonSerializers::makeErrorJson(400, "missing_condition", "Le champ 'condition' ('gt', 'lt' ou 'cross') est requis."));
        return;
    }

    bool enabled = true;
    if (doc.containsKey("enabled")) {
        if (!doc["enabled"].is<bool>()) {
            sendJsonResponse(server,
                             400,
                             JsonSerializers::makeErrorJson(400, "invalid_enabled_type", "Le champ 'enabled' doit etre un booleen."));
            return;
        }
        enabled = doc["enabled"].as<bool>();
    }

    float hysteresis = 0.0f;
    if (doc.containsKey("hysteresis")) {
        if (!doc["hysteresis"].is<float>() && !doc["hysteresis"].is<int>()) {
            sendJsonResponse(server,
                             400,
                             JsonSerializers::makeErrorJson(400, "invalid_hysteresis_type", "Le champ 'hysteresis' doit etre numerique."));
            return;
        }
        hysteresis = doc["hysteresis"].as<float>();
    }

    // Validation metier complete (C1, C2, S6) - en cas de refus, l'ancienne configuration reste intacte !
    const auto availableMeta = SensorManager::getInstance()->getAllMetadata();
    const ThresholdValidationResult validation =
        ThresholdValidator::validate(sensorId, thresholdVal, conditionStr, hysteresis, availableMeta);

    if (!validation.ok) {
        StaticJsonDocument<512> errDoc;
        errDoc["status"] = validation.httpStatus;
        errDoc["error"] = String(validation.errorCode.c_str());
        errDoc["message"] = String(validation.message.c_str());
        if (validation.errorCode == "threshold_out_of_bounds") {
            errDoc["min"] = validation.minAllowed;
            errDoc["max"] = validation.maxAllowed;
            errDoc["unit"] = String(validation.unit.c_str());
        }
        String errJson;
        serializeJson(errDoc, errJson);
        sendJsonResponse(server, validation.httpStatus, errJson);
        return;
    }

    led->configureThreshold(sensorId, thresholdVal, validation.parsedCondition, enabled, hysteresis);

    // Evaluation immediate si le mode auto est actif et le capteur disponible
    if (enabled) {
        SensorService* targetSensor = SensorManager::getInstance()->getSensorById(sensorId);
        if (targetSensor) {
            led->evaluateSensor(targetSensor->latestReading());
        }
    }

    StaticJsonDocument<512> respDoc;
    JsonSerializers::writeThresholdObject(respDoc.to<JsonObject>(), *led, *ClockService::getInstance());
    String out;
    serializeJson(respDoc, out);
    sendJsonResponse(server, 200, out);
}

void HandlerList::handleAllSensors(WebServer& server) {
    const auto* sensorMgr = SensorManager::getInstance();
    const auto* clock = ClockService::getInstance();

    DynamicJsonDocument doc(2048);
    JsonSerializers::writeClockObject(doc.createNestedObject("clock"), *clock);

    JsonArray arr = doc.createNestedArray("sensors");
    for (const SensorService* s : sensorMgr->getAllSensors()) {
        if (!s) continue;
        JsonSerializers::writeSensorObject(arr.createNestedObject(), *s, *clock, false);
    }

    String out;
    serializeJson(doc, out);
    sendJsonResponse(server, 200, out);
}

void HandlerList::handleSingleSensor(WebServer& server, int sensorId, bool wrapInArray) {
    const auto* sensorMgr = SensorManager::getInstance();
    const SensorService* sensor = sensorMgr->getSensorById(sensorId);
    if (!sensor) {
        sendJsonResponse(server,
                         404,
                         JsonSerializers::makeErrorJson(404, "sensor_not_found", "Aucun capteur ne correspond a cet identifiant."));
        return;
    }

    const auto* clock = ClockService::getInstance();
    DynamicJsonDocument doc(1024);

    if (wrapInArray) {
        JsonArray arr = doc.createNestedArray("sensors");
        JsonSerializers::writeSensorObject(arr.createNestedObject(), *sensor, *clock, true);
    } else {
        JsonSerializers::writeSensorObject(doc.to<JsonObject>(), *sensor, *clock, true);
    }

    String out;
    serializeJson(doc, out);
    sendJsonResponse(server, 200, out);
}

void HandlerList::handleMultipleSensors(WebServer& server, const String& idsCsv) {
    std::vector<int> ids;
    if (!StringUtils::parseIdList(idsCsv.c_str(), ids)) {
        sendJsonResponse(server,
                         400,
                         JsonSerializers::makeErrorJson(400, "invalid_ids", "Parametre 'ids' mal forme (attendu: liste d'entiers separes par des virgules)."));
        return;
    }

    const auto* sensorMgr = SensorManager::getInstance();
    const auto* clock = ClockService::getInstance();

    DynamicJsonDocument doc(2048);
    JsonArray arr = doc.createNestedArray("sensors");
    for (int id : ids) {
        const SensorService* s = sensorMgr->getSensorById(id);
        if (s) {
            JsonSerializers::writeSensorObject(arr.createNestedObject(), *s, *clock, false);
        }
    }

    String out;
    serializeJson(doc, out);
    sendJsonResponse(server, 200, out);
}

void HandlerList::handleSensorHistory(WebServer& server, int sensorId) {
    const SensorService* sensor = SensorManager::getInstance()->getSensorById(sensorId);
    if (!sensor) {
        sendJsonResponse(server,
                         404,
                         JsonSerializers::makeErrorJson(404, "sensor_not_found", "Aucun capteur ne correspond a cet identifiant."));
        return;
    }

    uint64_t sinceMs = 0;
    if (server.hasArg("since_ms")) {
        int parsedSince = 0;
        if (!StringUtils::parseStrictInt(server.arg("since_ms").c_str(), parsedSince) || parsedSince < 0) {
            sendJsonResponse(server,
                             400,
                             JsonSerializers::makeErrorJson(400, "invalid_since_ms", "Parametre 'since_ms' invalide."));
            return;
        }
        sinceMs = static_cast<uint64_t>(parsedSince);
    }

    size_t limit = 120; // Par defaut 120 derniers points (10 min a 5s) pour maitriser la taille JSON en RAM
    if (server.hasArg("limit")) {
        int parsedLimit = 0;
        if (!StringUtils::parseStrictInt(server.arg("limit").c_str(), parsedLimit) || parsedLimit <= 0 || parsedLimit > HISTORY_BUFFER_CAPACITY) {
            sendJsonResponse(server,
                             400,
                             JsonSerializers::makeErrorJson(400, "invalid_limit", "Parametre 'limit' hors bornes (1..360)."));
            return;
        }
        limit = static_cast<size_t>(parsedLimit);
    }

    const auto points = sensor->history().query(sinceMs, limit);
    const auto& meta = sensor->metadata();
    const auto* clock = ClockService::getInstance();

    // Capacite dynamique adaptee au nombre de points retournes
    const size_t jsonCap = 1024 + points.size() * 112;
    DynamicJsonDocument doc(jsonCap);

    doc["sensor_id"] = meta.id;
    doc["type"] = String(meta.type.c_str());
    doc["unit"] = String(meta.unit.c_str());
    doc["sample_interval_ms"] = HISTORY_SAMPLE_INTERVAL_MS;
    doc["buffer_capacity"] = sensor->history().capacity();
    doc["total_buffered"] = sensor->history().size();
    doc["returned_count"] = points.size();
    JsonSerializers::writeClockObject(doc.createNestedObject("clock"), *clock);

    JsonArray ptsArr = doc.createNestedArray("points");
    for (const auto& pt : points) {
        JsonObject o = ptsArr.createNestedObject();
        o["valid"] = pt.valid;
        if (pt.valid) {
            o["value"] = pt.value;
        } else {
            o["value"] = nullptr;
        }
        o["measured_at_ms"] = pt.measuredAtMs;
        if (!pt.isoTimestamp.empty()) {
            o["measured_at"] = String(pt.isoTimestamp.c_str());
        } else {
            o["measured_at"] = nullptr;
        }
    }

    String out;
    serializeJson(doc, out);
    sendJsonResponse(server, 200, out);
}

#endif // ARDUINO
