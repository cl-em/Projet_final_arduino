#include "SensorMath.h"
#include "../config/config.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace SensorMath {

    float round2Decimals(float value) {
        return std::round(value * 100.0f) / 100.0f;
    }

    int filterAdcSamples(const int* samples, size_t count) {
        if (!samples || count == 0) {
            return -1;
        }
        if (count == 1) {
            return samples[0];
        }

        std::vector<int> sorted(samples, samples + count);
        std::sort(sorted.begin(), sorted.end());

        size_t startIdx = (count >= 4) ? 1 : 0;
        size_t endIdx = (count >= 4) ? (count - 1) : count;

        long sum = 0;
        for (size_t i = startIdx; i < endIdx; ++i) {
            sum += sorted[i];
        }
        return static_cast<int>(sum / static_cast<long>(endIdx - startIdx));
    }

    SensorReading convertLightAdc(int rawAdc, uint64_t nowMs) {
        SensorReading reading;
        reading.measuredAtMs = nowMs;
        reading.rawAdc = rawAdc;

        if (rawAdc <= ADC_DISCONNECT_LOW_RAW || rawAdc >= ADC_DISCONNECT_HIGH_RAW) {
            reading.valid = false;
            reading.value = 0.0f;
            reading.status = SensorStatus::Disconnected;
            return reading;
        }

        const float voltage = static_cast<float>(rawAdc) * (ADC_REFERENCE_VOLTAGE / static_cast<float>(ADC_MAX_COUNTS));
        if (voltage <= 0.0f || voltage >= ADC_REFERENCE_VOLTAGE) {
            reading.valid = false;
            reading.status = SensorStatus::Disconnected;
            return reading;
        }

        const float ldrResistance = LIGHT_SERIES_RESISTOR * (ADC_REFERENCE_VOLTAGE - voltage) / voltage;
        if (ldrResistance <= 0.0f || !std::isfinite(ldrResistance)) {
            reading.valid = false;
            reading.status = SensorStatus::Disconnected;
            return reading;
        }

        const float lux = LIGHT_LUX_COEFFICIENT / ldrResistance;
        if (!std::isfinite(lux) || lux < LIGHT_MIN_VALID_LUX || lux > LIGHT_MAX_VALID_LUX) {
            reading.valid = false;
            reading.status = SensorStatus::OutOfRange;
            return reading;
        }

        reading.value = round2Decimals(lux);
        reading.valid = true;
        reading.status = SensorStatus::Ok;
        return reading;
    }

    SensorReading convertTemperatureAdc(int rawAdc, uint64_t nowMs) {
        SensorReading reading;
        reading.measuredAtMs = nowMs;
        reading.rawAdc = rawAdc;

        if (rawAdc <= ADC_DISCONNECT_LOW_RAW || rawAdc >= ADC_DISCONNECT_HIGH_RAW) {
            reading.valid = false;
            reading.value = 0.0f;
            reading.status = SensorStatus::Disconnected;
            return reading;
        }

        const float ratio = (static_cast<float>(ADC_MAX_COUNTS) / static_cast<float>(rawAdc)) - 1.0f;
        if (ratio <= 0.0f || !std::isfinite(ratio)) {
            reading.valid = false;
            reading.status = SensorStatus::Disconnected;
            return reading;
        }

        const float thermResistance = TEMP_SERIES_RESISTOR / ratio;
        if (thermResistance <= 0.0f || !std::isfinite(thermResistance)) {
            reading.valid = false;
            reading.status = SensorStatus::Disconnected;
            return reading;
        }

        const float lnRatio = std::log(thermResistance / THERMISTOR_NOMINAL_OHM);
        const float invKelvin = (lnRatio / THERMISTOR_B_COEFF) + (1.0f / (TEMPERATURE_NOMINAL_C + 273.15f));
        if (invKelvin <= 0.0f || !std::isfinite(invKelvin)) {
            reading.valid = false;
            reading.status = SensorStatus::OutOfRange;
            return reading;
        }

        const float celsius = (1.0f / invKelvin) - 273.15f;
        if (!std::isfinite(celsius) || celsius < TEMP_MIN_VALID_C || celsius > TEMP_MAX_VALID_C) {
            reading.valid = false;
            reading.status = SensorStatus::OutOfRange;
            return reading;
        }

        reading.value = round2Decimals(celsius);
        reading.valid = true;
        reading.status = SensorStatus::Ok;
        return reading;
    }

    const char* statusToString(SensorStatus status) {
        switch (status) {
            case SensorStatus::Initializing:
                return "initializing";
            case SensorStatus::Ok:
                return "ok";
            case SensorStatus::Disconnected:
                return "unavailable";
            case SensorStatus::OutOfRange:
                return "out_of_range";
            default:
                return "unavailable";
        }
    }

} // namespace SensorMath
