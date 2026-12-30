#include "LedController.h"

LedController::LedController()
    : isOn_(false),
      mode_(LedControlMode::Manual),
      lastSource_(LedChangeSource::Init),
      updatedAtMs_(0),
      threshold_(),
      hasPreviousValidSample_(false),
      previousValidValue_(0.0f) {}

void LedController::reset() {
    isOn_ = false;
    mode_ = LedControlMode::Manual;
    lastSource_ = LedChangeSource::Init;
    updatedAtMs_ = 0;
    threshold_ = ThresholdConfig();
    hasPreviousValidSample_ = false;
    previousValidValue_ = 0.0f;
}

void LedController::setStateInternal(bool newState, LedChangeSource source, uint64_t nowMs) {
    isOn_ = newState;
    lastSource_ = source;
    updatedAtMs_ = nowMs;
}

void LedController::setManualState(bool on, LedChangeSource source, uint64_t nowMs) {
    // Toute commande manuelle (API ou bouton) reprend la main et desactive le pilotage automatique
    if (mode_ == LedControlMode::Auto) {
        mode_ = LedControlMode::Manual;
        threshold_.enabled = false;
    }
    setStateInternal(on, source, nowMs);
}

void LedController::turnOn(LedChangeSource source, uint64_t nowMs) {
    setManualState(true, source, nowMs);
}

void LedController::turnOff(LedChangeSource source, uint64_t nowMs) {
    setManualState(false, source, nowMs);
}

void LedController::toggle(LedChangeSource source, uint64_t nowMs) {
    setManualState(!isOn_, source, nowMs);
}

void LedController::configureThreshold(int sensorId,
                                       float thresholdValue,
                                       ThresholdCondition condition,
                                       bool enabled,
                                       float hysteresis,
                                       uint64_t nowMs) {
    threshold_.configured = true;
    threshold_.sensorId = sensorId;
    threshold_.threshold = thresholdValue;
    threshold_.condition = condition;
    threshold_.enabled = enabled;
    threshold_.hysteresis = hysteresis >= 0.0f ? hysteresis : 0.0f;
    threshold_.updatedAtMs = nowMs;

    mode_ = enabled ? LedControlMode::Auto : LedControlMode::Manual;
    hasPreviousValidSample_ = false;
}

bool LedController::setAutoModeEnabled(bool enabled, uint64_t nowMs) {
    if (!threshold_.configured) {
        return false;
    }
    threshold_.enabled = enabled;
    threshold_.updatedAtMs = nowMs;
    mode_ = enabled ? LedControlMode::Auto : LedControlMode::Manual;
    hasPreviousValidSample_ = false;
    return true;
}

void LedController::clearThreshold(uint64_t nowMs) {
    threshold_ = ThresholdConfig();
    threshold_.updatedAtMs = nowMs;
    mode_ = LedControlMode::Manual;
    hasPreviousValidSample_ = false;
}

bool LedController::evaluateSensorReading(const SensorReading& reading, uint64_t nowMs) {
    if (!threshold_.configured || !threshold_.enabled || mode_ != LedControlMode::Auto) {
        return false;
    }
    // Securite S3 : si le capteur est debranche ou hors plage, on ne commute jamais la LED sur une fausse valeur
    if (!reading.valid) {
        return false;
    }

    const float val = reading.value;
    const float limit = threshold_.threshold;
    const float hyst = threshold_.hysteresis;
    const bool previousLed = isOn_;

    switch (threshold_.condition) {
        case ThresholdCondition::GreaterThan: {
            if (!isOn_ && val > limit) {
                setStateInternal(true, LedChangeSource::Threshold, nowMs);
            } else if (isOn_ && val < (limit - hyst)) {
                setStateInternal(false, LedChangeSource::Threshold, nowMs);
            }
            break;
        }
        case ThresholdCondition::LessThan: {
            if (!isOn_ && val < limit) {
                setStateInternal(true, LedChangeSource::Threshold, nowMs);
            } else if (isOn_ && val > (limit + hyst)) {
                setStateInternal(false, LedChangeSource::Threshold, nowMs);
            }
            break;
        }
        case ThresholdCondition::Cross: {
            if (hasPreviousValidSample_) {
                const bool crossedUp = (previousValidValue_ < limit && val > limit);
                const bool crossedDown = (previousValidValue_ > limit && val < limit);
                if (crossedUp || crossedDown) {
                    setStateInternal(!isOn_, LedChangeSource::Threshold, nowMs);
                }
            }
            break;
        }
    }

    previousValidValue_ = val;
    hasPreviousValidSample_ = true;
    return isOn_ != previousLed;
}

const char* LedController::modeToString(LedControlMode mode) {
    return (mode == LedControlMode::Auto) ? "auto" : "manual";
}

const char* LedController::sourceToString(LedChangeSource source) {
    switch (source) {
        case LedChangeSource::Init:      return "init";
        case LedChangeSource::Api:       return "api";
        case LedChangeSource::Threshold: return "threshold";
        case LedChangeSource::Button:    return "button";
        default:                         return "unknown";
    }
}

const char* LedController::conditionToString(ThresholdCondition condition) {
    switch (condition) {
        case ThresholdCondition::GreaterThan: return "gt";
        case ThresholdCondition::LessThan:    return "lt";
        case ThresholdCondition::Cross:       return "cross";
        default:                              return "gt";
    }
}
