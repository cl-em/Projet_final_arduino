#include "ThresholdValidator.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>

namespace ThresholdValidator {

    static std::string toLowerAscii(const std::string& input) {
        std::string out = input;
        std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        return out;
    }

    bool parseConditionCode(int code, ThresholdCondition& outCondition) {
        switch (code) {
            case 0:
                outCondition = ThresholdCondition::GreaterThan;
                return true;
            case 1:
                outCondition = ThresholdCondition::LessThan;
                return true;
            case 2:
                outCondition = ThresholdCondition::Cross;
                return true;
            default:
                return false;
        }
    }

    bool parseConditionString(const std::string& rawCondition, ThresholdCondition& outCondition) {
        const std::string norm = toLowerAscii(rawCondition);
        if (norm == "gt" || norm == ">" || norm == "greater" || norm == "above" || norm == "superieur" || norm == "0") {
            outCondition = ThresholdCondition::GreaterThan;
            return true;
        }
        if (norm == "lt" || norm == "<" || norm == "less" || norm == "below" || norm == "inferieur" || norm == "1") {
            outCondition = ThresholdCondition::LessThan;
            return true;
        }
        if (norm == "cross" || norm == "switch" || norm == "toggle" || norm == "bascule" || norm == "2") {
            outCondition = ThresholdCondition::Cross;
            return true;
        }
        return false;
    }

    ThresholdValidationResult validate(int sensorId,
                                       float thresholdValue,
                                       const std::string& conditionStr,
                                       float hysteresis,
                                       const std::vector<SensorMetadata>& availableSensors) {
        ThresholdValidationResult res;

        // 1. Verifier que le capteur existe
        const SensorMetadata* targetSensor = nullptr;
        for (const auto& meta : availableSensors) {
            if (meta.id == sensorId) {
                targetSensor = &meta;
                break;
            }
        }

        if (!targetSensor) {
            res.ok = false;
            res.httpStatus = 404;
            res.errorCode = "sensor_not_found";
            res.message = "Capteur introuvable pour l'identifiant demande.";
            return res;
        }

        res.minAllowed = targetSensor->minThreshold;
        res.maxAllowed = targetSensor->maxThreshold;
        res.unit = targetSensor->unit;

        // 2. Verifier la condition de declenchement
        ThresholdCondition parsedCond = ThresholdCondition::GreaterThan;
        if (!parseConditionString(conditionStr, parsedCond)) {
            res.ok = false;
            res.httpStatus = 400;
            res.errorCode = "invalid_condition";
            res.message = "Condition de declenchement invalide (valeurs acceptees : 'gt', 'lt', 'cross').";
            return res;
        }
        res.parsedCondition = parsedCond;

        // 3. Verifier que la valeur du seuil est un nombre fini dans les bornes physiques du capteur
        if (!std::isfinite(thresholdValue)) {
            res.ok = false;
            res.httpStatus = 400;
            res.errorCode = "invalid_threshold_value";
            res.message = "La valeur du seuil doit etre un nombre fini valide.";
            return res;
        }

        if (thresholdValue < targetSensor->minThreshold || thresholdValue > targetSensor->maxThreshold) {
            char buf[160];
            std::snprintf(buf,
                          sizeof(buf),
                          "Valeur de seuil hors bornes pour le capteur %s (attendu entre %.1f et %.1f %s).",
                          targetSensor->name.c_str(),
                          targetSensor->minThreshold,
                          targetSensor->maxThreshold,
                          targetSensor->unit.c_str());
            res.ok = false;
            res.httpStatus = 400;
            res.errorCode = "threshold_out_of_bounds";
            res.message = buf;
            return res;
        }

        // 4. Verifier l'hysteresis optionnelle
        const float maxHyst = (targetSensor->maxThreshold - targetSensor->minThreshold) * 0.5f;
        if (!std::isfinite(hysteresis) || hysteresis < 0.0f || hysteresis > maxHyst) {
            res.ok = false;
            res.httpStatus = 400;
            res.errorCode = "invalid_hysteresis";
            res.message = "L'hysteresis doit etre positive ou nulle et coherente avec l'echelle du capteur.";
            return res;
        }

        res.ok = true;
        res.httpStatus = 200;
        return res;
    }

} // namespace ThresholdValidator
