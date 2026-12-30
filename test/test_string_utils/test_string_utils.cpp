#include <unity.h>
#ifdef ARDUINO
#include <Arduino.h>
#endif

#include "utils/StringUtils.h"

void setUp() {}
void tearDown() {}

void test_parse_strict_int_valid_values() {
    int val = -999;
    TEST_ASSERT_TRUE(StringUtils::parseStrictInt("0", val));
    TEST_ASSERT_EQUAL_INT(0, val);

    TEST_ASSERT_TRUE(StringUtils::parseStrictInt(" 42 ", val));
    TEST_ASSERT_EQUAL_INT(42, val);

    TEST_ASSERT_TRUE(StringUtils::parseStrictInt("-15", val));
    TEST_ASSERT_EQUAL_INT(-15, val);
}

void test_parse_strict_int_rejects_malformed() {
    int val = 123;
    TEST_ASSERT_FALSE(StringUtils::parseStrictInt("", val));
    TEST_ASSERT_FALSE(StringUtils::parseStrictInt("   ", val));
    TEST_ASSERT_FALSE(StringUtils::parseStrictInt("abc", val));
    TEST_ASSERT_FALSE(StringUtils::parseStrictInt("12abc", val));
    TEST_ASSERT_FALSE(StringUtils::parseStrictInt("3.14", val));
    TEST_ASSERT_FALSE(StringUtils::parseStrictInt("-", val));
}

void test_parse_id_list_valid_and_invalid() {
    std::vector<int> ids;
    TEST_ASSERT_TRUE(StringUtils::parseIdList("0, 1, 2", ids));
    TEST_ASSERT_EQUAL_UINT32(3, static_cast<uint32_t>(ids.size()));
    TEST_ASSERT_EQUAL_INT(0, ids[0]);
    TEST_ASSERT_EQUAL_INT(1, ids[1]);
    TEST_ASSERT_EQUAL_INT(2, ids[2]);

    TEST_ASSERT_FALSE(StringUtils::parseIdList("", ids));
    TEST_ASSERT_FALSE(StringUtils::parseIdList("0,abc", ids));
    TEST_ASSERT_FALSE(StringUtils::parseIdList("0,", ids));
}

void test_match_sensor_dynamic_routes() {
    const auto detail0 = StringUtils::matchSensorRoute("/api/sensors/0");
    TEST_ASSERT_EQUAL_INT(static_cast<int>(DynamicRouteType::SensorDetail), static_cast<int>(detail0.type));
    TEST_ASSERT_EQUAL_INT(0, detail0.sensorId);

    const auto detailTrailing = StringUtils::matchSensorRoute("/api/sensors/1/");
    TEST_ASSERT_EQUAL_INT(static_cast<int>(DynamicRouteType::SensorDetail), static_cast<int>(detailTrailing.type));
    TEST_ASSERT_EQUAL_INT(1, detailTrailing.sensorId);

    const auto hist = StringUtils::matchSensorRoute("/api/sensors/0/history");
    TEST_ASSERT_EQUAL_INT(static_cast<int>(DynamicRouteType::SensorHistory), static_cast<int>(hist.type));
    TEST_ASSERT_EQUAL_INT(0, hist.sensorId);

    const auto badId = StringUtils::matchSensorRoute("/api/sensors/abc");
    TEST_ASSERT_EQUAL_INT(static_cast<int>(DynamicRouteType::InvalidSensorId), static_cast<int>(badId.type));

    const auto negId = StringUtils::matchSensorRoute("/api/sensors/-1");
    TEST_ASSERT_EQUAL_INT(static_cast<int>(DynamicRouteType::InvalidSensorId), static_cast<int>(negId.type));

    const auto unrelated = StringUtils::matchSensorRoute("/api/led");
    TEST_ASSERT_EQUAL_INT(static_cast<int>(DynamicRouteType::None), static_cast<int>(unrelated.type));
}

static int runUnitySuite() {
    UNITY_BEGIN();
    RUN_TEST(test_parse_strict_int_valid_values);
    RUN_TEST(test_parse_strict_int_rejects_malformed);
    RUN_TEST(test_parse_id_list_valid_and_invalid);
    RUN_TEST(test_match_sensor_dynamic_routes);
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
