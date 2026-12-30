#ifndef THRESHOLD_VALIDATOR_H
#define THRESHOLD_VALIDATOR_H

#include <string>
#include <vector>
#include "LedController.h"
#include "SensorTypes.h"

struct ThresholdValidationResult {
    bool ok = false;
    int httpStatus = 200;
    std::string errorCode;
    std::string message;
    ThresholdCondition parsedCondition = ThresholdCondition::GreaterThan;
    float minAllowed = 0.0f;
    float maxAllowed = 0.0f;
    std::string unit;
};

namespace ThresholdValidator {

    /**
     * @brief Analyse une condition textuelle ("gt", "lt", "cross", ">", "<")
     * ou entiere legacy ("0", "1", "2").
     */
    bool parseConditionString(const std::string& rawCondition, ThresholdCondition& outCondition);

    /**
     * @brief Analyse un entier legacy (0 = gt, 1 = lt, 2 = cross).
     */
    bool parseConditionCode(int code, ThresholdCondition& outCondition);

    /**
     * @brief Valide completement une demande de configuration de seuil avant son application (C1, C2, S6).
     * Refuse avec 404 un capteur inexistant et avec 400 une valeur NaN/Inf, hors bornes physiques,
     * ou une hysteresis invalide.
     */
    ThresholdValidationResult validate(int sensorId,
                                       float thresholdValue,
                                       const std::string& conditionStr,
                                       float hysteresis,
                                       const std::vector<SensorMetadata>& availableSensors);

} // namespace ThresholdValidator

#endif // THRESHOLD_VALIDATOR_H
