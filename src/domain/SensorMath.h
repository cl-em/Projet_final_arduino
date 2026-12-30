#ifndef SENSOR_MATH_H
#define SENSOR_MATH_H

#include <cstddef>
#include <cstdint>
#include "SensorTypes.h"

namespace SensorMath {

    /**
     * @brief Filtre une serie d'echantillons ADC (moyenne tronquee sans les extremes si count >= 4).
     */
    int filterAdcSamples(const int* samples, size_t count);

    /**
     * @brief Convertit une lecture brute ADC 12 bits (0..4095) en eclairement lumineux (lux).
     * Detecte explicitement un capteur debranche / court-circuite (valid = false, jamais un faux 0).
     */
    SensorReading convertLightAdc(int rawAdc, uint64_t nowMs);

    /**
     * @brief Convertit une lecture brute ADC 12 bits (0..4095) d'une thermistance NTC en degres Celsius.
     * Detecte explicitement un capteur debranche ou hors plage physique [-40, 125] °C.
     */
    SensorReading convertTemperatureAdc(int rawAdc, uint64_t nowMs);

    /**
     * @brief Arrondit un flottant a 2 decimales.
     */
    float round2Decimals(float value);

    /**
     * @brief Traduit l'etat d'un capteur en chaine stable pour l'API JSON.
     */
    const char* statusToString(SensorStatus status);

} // namespace SensorMath

#endif // SENSOR_MATH_H
