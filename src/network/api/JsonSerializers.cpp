#ifdef ARDUINO

#include "JsonSerializers.h"
#include "../../domain/SensorMath.h"
#include "../../services/sensors/SensorManager.h"

namespace JsonSerializers {

    void writeClockObject(JsonObject obj, const ClockService& clock) {
        const uint64_t nowMs = clock.uptimeMs();
        const bool synced = clock.isClockSynced();
        obj["uptime_ms"] = nowMs;
        obj["clock_synced"] = synced;
        if (synced) {
            obj["timestamp"] = String(clock.currentIsoUtc().c_str());
        } else {
            obj["timestamp"] = nullptr;
        }
    }

    void writeSensorObject(JsonObject obj,
                           const SensorService& sensor,
                           const ClockService& clock,
                           bool includeStats) {
        const auto& meta = sensor.metadata();
        const auto& r = sensor.latestReading();
        const uint64_t nowMs = clock.uptimeMs();

        // Nom UTF-8 propre pour les capteurs standards
        const char* displayName = meta.name.c_str();
        if (meta.id == 0) displayName = "Luminosité";
        else if (meta.id == 1) displayName = "Température";

        obj["id"] = meta.id;
        obj["type"] = String(meta.type.c_str());
        obj["name"] = displayName;
        obj["unit"] = String(meta.unit.c_str());
        obj["pin"] = meta.pin;
        obj["pos"] = meta.pin; // Compatibilite ascendante
        obj["valid"] = r.valid;
        obj["status"] = SensorMath::statusToString(r.status);
        obj["min_threshold"] = meta.minThreshold;
        obj["max_threshold"] = meta.maxThreshold;

        // S3 : Jamais un faux 0 si le capteur est debranche ou non stabilise !
        if (r.valid) {
            obj["value"] = r.value;
            obj["val"] = r.value;
        } else {
            obj["value"] = nullptr;
            obj["val"] = nullptr;
        }

        obj["measured_at_ms"] = r.measuredAtMs;
        obj["age_ms"] = (r.measuredAtMs > 0 && nowMs >= r.measuredAtMs)
                            ? (nowMs - r.measuredAtMs)
                            : 0ULL;

        const std::string iso = (r.measuredAtMs > 0) ? clock.isoUtcForUptimeMs(r.measuredAtMs) : "";
        if (!iso.empty()) {
            obj["measured_at"] = String(iso.c_str());
        } else {
            obj["measured_at"] = nullptr;
        }

        if (includeStats) {
            JsonObject stats = obj.createNestedObject("stats");
            stats["has_data"] = sensor.hasRecordedStats();
            stats["samples"] = sensor.validSampleCount();
            if (sensor.hasRecordedStats()) {
                stats["min"] = sensor.minRecorded();
                stats["max"] = sensor.maxRecorded();
            } else {
                stats["min"] = nullptr;
                stats["max"] = nullptr;
            }
        }
    }

    void writeLedObject(JsonObject obj,
                        const LedService& ledService,
                        const ClockService& clock) {
        const auto& ctrl = ledService.controller();
        obj["on"] = ctrl.isOn();
        obj["status"] = ctrl.statusInt();
        obj["mode"] = LedController::modeToString(ctrl.mode());
        obj["pin"] = ledService.pin();
        obj["pos"] = ledService.pin();
        obj["last_source"] = LedController::sourceToString(ctrl.lastSource());
        obj["updated_at_ms"] = ctrl.updatedAtMs();

        const std::string iso = clock.isoUtcForUptimeMs(ctrl.updatedAtMs());
        if (!iso.empty()) {
            obj["updated_at"] = String(iso.c_str());
        } else {
            obj["updated_at"] = nullptr;
        }
    }

    void writeThresholdObject(JsonObject obj,
                              const LedService& ledService,
                              const ClockService& clock) {
        const auto& ctrl = ledService.controller();
        const auto& th = ctrl.thresholdConfig();

        obj["configured"] = th.configured;
        obj["enabled"] = th.enabled;
        obj["mode"] = LedController::modeToString(ctrl.mode());
        obj["led_on"] = ctrl.isOn();
        obj["updated_at_ms"] = th.updatedAtMs;

        const std::string iso = clock.isoUtcForUptimeMs(th.updatedAtMs);
        if (!iso.empty()) {
            obj["updated_at"] = String(iso.c_str());
        } else {
            obj["updated_at"] = nullptr;
        }

        if (!th.configured) {
            obj["sensor_id"] = nullptr;
            obj["sensor_name"] = nullptr;
            obj["unit"] = nullptr;
            obj["threshold"] = nullptr;
            obj["condition"] = nullptr;
            obj["hysteresis"] = 0.0f;
            // Champs legacy pour compatibilite
            obj["sensor"] = -1;
            obj["val"] = -1;
            return;
        }

        const SensorService* s = SensorManager::getInstance()->getSensorById(th.sensorId);
        const char* sName = (th.sensorId == 0) ? "Luminosité" : ((th.sensorId == 1) ? "Température" : "Capteur");

        obj["sensor_id"] = th.sensorId;
        obj["sensor_name"] = s ? sName : nullptr;
        obj["unit"] = s ? s->metadata().unit.c_str() : nullptr;
        obj["threshold"] = th.threshold;
        obj["condition"] = LedController::conditionToString(th.condition);
        obj["hysteresis"] = th.hysteresis;

        // Champs legacy
        obj["sensor"] = th.sensorId;
        obj["val"] = th.threshold;
    }

    String makeErrorJson(int httpStatus,
                         const char* errorCode,
                         const char* message) {
        StaticJsonDocument<384> doc;
        doc["status"] = httpStatus;
        doc["error"] = errorCode;
        doc["message"] = message;
        String out;
        serializeJson(doc, out);
        return out;
    }

} // namespace JsonSerializers

#endif // ARDUINO
