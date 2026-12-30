#include <unity.h>
#ifdef ARDUINO
#include <Arduino.h>
#endif

#include <cmath>
#include <limits>
#include "domain/ThresholdValidator.h"

static std::vector<SensorMetadata> gSensors;

void setUp() {
    gSensors = {
        {0, "light", "Luminosite", "lux", 32, 0.0f, 100000.0f},
        {1, "temperature", "Temperature", "°C", 33, -40.0f, 125.0f}
    };
}

void tearDown() {}

void test_valid_light_threshold() {
    const auto res = ThresholdValidator::validate(0, 350.0f, "lt", 5.0f, gSensors);
    TEST_ASSERT_TRUE(res.ok);
    TEST_ASSERT_EQUAL_INT(200, res.httpStatus);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ThresholdCondition::LessThan), static_cast<int>(res.parsedCondition));
}

void test_valid_temperature_threshold_and_legacy_codes() {
    const auto r0 = ThresholdValidator::validate(1, 27.5f, "0", 0.5f, gSensors);
    const auto r1 = ThresholdValidator::validate(1, -5.0f, "inferieur", 0.0f, gSensors);
    const auto r2 = ThresholdValidator::validate(0, 500.0f, "2", 0.0f, gSensors);

    TEST_ASSERT_TRUE(r0.ok);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ThresholdCondition::GreaterThan), static_cast<int>(r0.parsedCondition));
    TEST_ASSERT_TRUE(r1.ok);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ThresholdCondition::LessThan), static_cast<int>(r1.parsedCondition));
    TEST_ASSERT_TRUE(r2.ok);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ThresholdCondition::Cross), static_cast<int>(r2.parsedCondition));
}

void test_unknown_sensor_returns_404() {
    const auto res = ThresholdValidator::validate(99, 100.0f, "gt", 0.0f, gSensors);
    TEST_ASSERT_FALSE(res.ok);
    TEST_ASSERT_EQUAL_INT(404, res.httpStatus);
    TEST_ASSERT_EQUAL_STRING("sensor_not_found", res.errorCode.c_str());
}

void test_out_of_bounds_light_rejected_with_400() {
    const auto neg = ThresholdValidator::validate(0, -1.0f, "lt", 0.0f, gSensors);
    const auto huge = ThresholdValidator::validate(0, 250000.0f, "gt", 0.0f, gSensors);

    TEST_ASSERT_FALSE(neg.ok);
    TEST_ASSERT_EQUAL_INT(400, neg.httpStatus);
    TEST_ASSERT_EQUAL_STRING("threshold_out_of_bounds", neg.errorCode.c_str());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, neg.minAllowed);
    TEST_ASSERT_FLOAT_WITHIN(1.0f, 100000.0f, neg.maxAllowed);

    TEST_ASSERT_FALSE(huge.ok);
    TEST_ASSERT_EQUAL_INT(400, huge.httpStatus);
}

void test_out_of_bounds_temperature_rejected_with_400() {
    const auto cold = ThresholdValidator::validate(1, -60.0f, "lt", 0.0f, gSensors);
    const auto hot = ThresholdValidator::validate(1, 200.0f, "gt", 0.0f, gSensors);

    TEST_ASSERT_FALSE(cold.ok);
    TEST_ASSERT_EQUAL_INT(400, cold.httpStatus);
    TEST_ASSERT_EQUAL_STRING("threshold_out_of_bounds", cold.errorCode.c_str());

    TEST_ASSERT_FALSE(hot.ok);
    TEST_ASSERT_EQUAL_INT(400, hot.httpStatus);
}

void test_nan_and_invalid_condition_rejected() {
    const float nanVal = std::numeric_limits<float>::quiet_NaN();
    const auto nanRes = ThresholdValidator::validate(0, nanVal, "gt", 0.0f, gSensors);
    TEST_ASSERT_FALSE(nanRes.ok);
    TEST_ASSERT_EQUAL_INT(400, nanRes.httpStatus);
    TEST_ASSERT_EQUAL_STRING("invalid_threshold_value", nanRes.errorCode.c_str());

    const auto badCond = ThresholdValidator::validate(0, 100.0f, "equals", 0.0f, gSensors);
    TEST_ASSERT_FALSE(badCond.ok);
    TEST_ASSERT_EQUAL_INT(400, badCond.httpStatus);
    TEST_ASSERT_EQUAL_STRING("invalid_condition", badCond.errorCode.c_str());
}

void test_negative_hysteresis_rejected() {
    const auto res = ThresholdValidator::validate(1, 25.0f, "gt", -2.0f, gSensors);
    TEST_ASSERT_FALSE(res.ok);
    TEST_ASSERT_EQUAL_INT(400, res.httpStatus);
    TEST_ASSERT_EQUAL_STRING("invalid_hysteresis", res.errorCode.c_str());
}

static int runUnitySuite() {
    UNITY_BEGIN();
    RUN_TEST(test_valid_light_threshold);
    RUN_TEST(test_valid_temperature_threshold_and_legacy_codes);
    RUN_TEST(test_unknown_sensor_returns_404);
    RUN_TEST(test_out_of_bounds_light_rejected_with_400);
    RUN_TEST(test_out_of_bounds_temperature_rejected_with_400);
    RUN_TEST(test_nan_and_invalid_condition_rejected);
    RUN_TEST(test_negative_hysteresis_rejected);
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
