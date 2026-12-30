#include <unity.h>
#ifdef ARDUINO
#include <Arduino.h>
#endif

#include "domain/SensorMath.h"

void setUp() {}
void tearDown() {}

void test_filter_adc_samples_removes_outliers() {
    // 0 et 4095 sont deux pics parasites ; les 6 valeurs centrales valent ~2000
    const int samples[8] = {2000, 0, 2004, 1996, 4095, 2002, 1998, 2000};
    const int filtered = SensorMath::filterAdcSamples(samples, 8);
    TEST_ASSERT_INT_WITHIN(3, 2000, filtered);
}

void test_filter_adc_samples_edge_cases() {
    TEST_ASSERT_EQUAL_INT(-1, SensorMath::filterAdcSamples(nullptr, 0));
    const int single[1] = {1234};
    TEST_ASSERT_EQUAL_INT(1234, SensorMath::filterAdcSamples(single, 1));
}

void test_light_nominal_mid_scale() {
    // A mi-echelle (raw ~ 2048), V ~ 1.65V -> R_ldr ~ 10kOhm -> lux ~ 50.0
    const SensorReading r = SensorMath::convertLightAdc(2048, 1500ULL);
    TEST_ASSERT_TRUE(r.valid);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(SensorStatus::Ok), static_cast<int>(r.status));
    TEST_ASSERT_FLOAT_WITHIN(1.0f, 50.0f, r.value);
    TEST_ASSERT_EQUAL_UINT32(1500U, static_cast<uint32_t>(r.measuredAtMs));
}

void test_light_monotonic_brightness() {
    const SensorReading dim = SensorMath::convertLightAdc(600, 100ULL);
    const SensorReading bright = SensorMath::convertLightAdc(3400, 200ULL);
    TEST_ASSERT_TRUE(dim.valid);
    TEST_ASSERT_TRUE(bright.valid);
    TEST_ASSERT_TRUE(bright.value > dim.value);
}

void test_light_disconnected_low_and_high_never_valid() {
    // S3 : un capteur debranche ne doit JAMAIS etre considere comme une mesure valide a 0
    const SensorReading low = SensorMath::convertLightAdc(0, 500ULL);
    const SensorReading nearLow = SensorMath::convertLightAdc(5, 500ULL);
    const SensorReading high = SensorMath::convertLightAdc(4095, 500ULL);
    const SensorReading nearHigh = SensorMath::convertLightAdc(4090, 500ULL);

    TEST_ASSERT_FALSE(low.valid);
    TEST_ASSERT_FALSE(nearLow.valid);
    TEST_ASSERT_FALSE(high.valid);
    TEST_ASSERT_FALSE(nearHigh.valid);
    TEST_ASSERT_EQUAL_STRING("unavailable", SensorMath::statusToString(low.status));
    TEST_ASSERT_EQUAL_STRING("unavailable", SensorMath::statusToString(high.status));
}

void test_temperature_nominal_25c() {
    // A raw = 2048 (~4095/2), R_ntc ~ 10kOhm = R_nominal -> T ~ 25.0 °C
    const SensorReading r = SensorMath::convertTemperatureAdc(2048, 2500ULL);
    TEST_ASSERT_TRUE(r.valid);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(SensorStatus::Ok), static_cast<int>(r.status));
    TEST_ASSERT_FLOAT_WITHIN(0.3f, 25.0f, r.value);
}

void test_temperature_disconnected_extremes_no_div_by_zero() {
    // Verifie l'absence de division par zero a raw=0 et raw=4095 (S3)
    const SensorReading low = SensorMath::convertTemperatureAdc(0, 100ULL);
    const SensorReading high = SensorMath::convertTemperatureAdc(4095, 100ULL);

    TEST_ASSERT_FALSE(low.valid);
    TEST_ASSERT_FALSE(high.valid);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(SensorStatus::Disconnected), static_cast<int>(low.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(SensorStatus::Disconnected), static_cast<int>(high.status));
}

void test_status_to_string_labels() {
    TEST_ASSERT_EQUAL_STRING("initializing", SensorMath::statusToString(SensorStatus::Initializing));
    TEST_ASSERT_EQUAL_STRING("ok", SensorMath::statusToString(SensorStatus::Ok));
    TEST_ASSERT_EQUAL_STRING("unavailable", SensorMath::statusToString(SensorStatus::Disconnected));
    TEST_ASSERT_EQUAL_STRING("out_of_range", SensorMath::statusToString(SensorStatus::OutOfRange));
}

static int runUnitySuite() {
    UNITY_BEGIN();
    RUN_TEST(test_filter_adc_samples_removes_outliers);
    RUN_TEST(test_filter_adc_samples_edge_cases);
    RUN_TEST(test_light_nominal_mid_scale);
    RUN_TEST(test_light_monotonic_brightness);
    RUN_TEST(test_light_disconnected_low_and_high_never_valid);
    RUN_TEST(test_temperature_nominal_25c);
    RUN_TEST(test_temperature_disconnected_extremes_no_div_by_zero);
    RUN_TEST(test_status_to_string_labels);
    return UNITY_END();
}

#ifdef ARDUINO
void setup() {
    delay(2000);
    runUnitySuite();
}
void loop() {}
#else
int main() {
    return runUnitySuite();
}
#endif
