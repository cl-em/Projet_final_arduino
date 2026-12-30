#include <unity.h>
#ifdef ARDUINO
#include <Arduino.h>
#endif

#include "domain/HistoryBuffer.h"

void setUp() {}
void tearDown() {}

void test_empty_history_buffer() {
    HistoryBuffer buf(5);
    TEST_ASSERT_TRUE(buf.empty());
    TEST_ASSERT_EQUAL_UINT32(0, static_cast<uint32_t>(buf.size()));
    TEST_ASSERT_EQUAL_UINT32(5, static_cast<uint32_t>(buf.capacity()));
    TEST_ASSERT_EQUAL_UINT32(0, static_cast<uint32_t>(buf.query().size()));
}

void test_circular_wrap_around_preserves_chronological_order() {
    HistoryBuffer buf(4);
    for (int i = 1; i <= 6; ++i) {
        HistoryPoint pt;
        pt.value = static_cast<float>(i * 10);
        pt.valid = true;
        pt.measuredAtMs = static_cast<uint64_t>(i * 1000);
        buf.push(pt);
    }

    // Capacite 4 apres 6 ajouts -> doit garder les points 3, 4, 5, 6 dans cet ordre
    TEST_ASSERT_EQUAL_UINT32(4, static_cast<uint32_t>(buf.size()));
    const auto pts = buf.query();
    TEST_ASSERT_EQUAL_UINT32(4, static_cast<uint32_t>(pts.size()));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 30.0f, pts[0].value);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 40.0f, pts[1].value);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 50.0f, pts[2].value);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 60.0f, pts[3].value);
}

void test_query_since_ms_and_limit_and_gaps() {
    HistoryBuffer buf(10);
    buf.push({100.0f, true, 1000ULL, "2026-12-30T14:00:01Z"});
    buf.push({0.0f, false, 2000ULL, "2026-12-30T14:00:06Z"}); // Trou capteur debranche
    buf.push({120.0f, true, 3000ULL, "2026-12-30T14:00:11Z"});
    buf.push({130.0f, true, 4000ULL, "2026-12-30T14:00:16Z"});

    const auto since2000 = buf.query(2000ULL, 0);
    TEST_ASSERT_EQUAL_UINT32(3, static_cast<uint32_t>(since2000.size()));
    TEST_ASSERT_FALSE(since2000[0].valid);
    TEST_ASSERT_TRUE(since2000[1].valid);

    const auto last2 = buf.query(0ULL, 2);
    TEST_ASSERT_EQUAL_UINT32(2, static_cast<uint32_t>(last2.size()));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 120.0f, last2[0].value);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 130.0f, last2[1].value);
}

static int runUnitySuite() {
    UNITY_BEGIN();
    RUN_TEST(test_empty_history_buffer);
    RUN_TEST(test_circular_wrap_around_preserves_chronological_order);
    RUN_TEST(test_query_since_ms_and_limit_and_gaps);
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
