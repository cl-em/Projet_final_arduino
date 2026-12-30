#ifndef LED_CONTROLLER_H
#define LED_CONTROLLER_H

#include <cstdint>
#include "SensorTypes.h"

enum class LedControlMode {
    Manual,
    Auto
};

enum class LedChangeSource {
    Init,
    Api,
    Threshold,
    Button
};

enum class ThresholdCondition {
    GreaterThan = 0, // Allume la LED si mesure > seuil
    LessThan = 1,    // Allume la LED si mesure < seuil
    Cross = 2        // Inverse la LED a chaque franchissement du seuil
};

struct ThresholdConfig {
    bool configured = false;
    bool enabled = false;
    int sensorId = -1;
    float threshold = 0.0f;
    ThresholdCondition condition = ThresholdCondition::GreaterThan;
    float hysteresis = 0.0f;
    uint64_t updatedAtMs = 0;
};

/**
 * @brief Automate d'etat pur de la LED et du fonctionnement automatique par seuil.
 * Separe explicitement le mode "manual" et le mode "auto" (Rubrique B1, B2, C1, C2) :
 * - Une commande manuelle (API ou bouton physique) bascule le mode en "manual"
 *   (enabled = false) tout en conservant les parametres du seuil en memoire.
 * - L'activation d'un seuil (enabled = true) bascule le mode en "auto".
 * - Une mesure invalide (capteur debranche) ne declenche jamais d'action erratique.
 */
class LedController {
private:
    bool isOn_;
    LedControlMode mode_;
    LedChangeSource lastSource_;
    uint64_t updatedAtMs_;
    ThresholdConfig threshold_;
    bool hasPreviousValidSample_;
    float previousValidValue_;

    void setStateInternal(bool newState, LedChangeSource source, uint64_t nowMs);

public:
    LedController();

    void reset();

    // Commandes manuelles (API REST ou bouton physique de la carte)
    void turnOn(LedChangeSource source, uint64_t nowMs);
    void turnOff(LedChangeSource source, uint64_t nowMs);
    void toggle(LedChangeSource source, uint64_t nowMs);
    void setManualState(bool on, LedChangeSource source, uint64_t nowMs);

    // Gestion du seuil automatique
    void configureThreshold(int sensorId,
                            float thresholdValue,
                            ThresholdCondition condition,
                            bool enabled,
                            float hysteresis,
                            uint64_t nowMs);
    bool setAutoModeEnabled(bool enabled, uint64_t nowMs);
    void clearThreshold(uint64_t nowMs);

    // Evaluation periodique non bloquante d'une lecture capteur
    // Retourne true si l'etat de la LED a change.
    bool evaluateSensorReading(const SensorReading& reading, uint64_t nowMs);

    // Accesseurs d'etat
    bool isOn() const { return isOn_; }
    int statusInt() const { return isOn_ ? 1 : 0; }
    LedControlMode mode() const { return mode_; }
    LedChangeSource lastSource() const { return lastSource_; }
    uint64_t updatedAtMs() const { return updatedAtMs_; }
    const ThresholdConfig& thresholdConfig() const { return threshold_; }

    static const char* modeToString(LedControlMode mode);
    static const char* sourceToString(LedChangeSource source);
    static const char* conditionToString(ThresholdCondition condition);
};

#endif // LED_CONTROLLER_H
