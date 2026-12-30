#include <unity.h>
#ifdef ARDUINO
#include <Arduino.h>
#endif

#include "domain/LedController.h"

static LedController gLed;

void setUp() {
    gLed.reset();
}

void tearDown() {}

static SensorReading makeValidReading(float val, uint64_t tMs = 1000ULL) {
    SensorReading r;
    r.value = val;
    r.valid = true;
    r.status = SensorStatus::Ok;
    r.measuredAtMs = tMs;
    r.rawAdc = 2000;
    return r;
}

static SensorReading makeDisconnectedReading(uint64_t tMs = 1000ULL) {
    SensorReading r;
    r.value = 0.0f;
    r.valid = false;
    r.status = SensorStatus::Disconnected;
    r.measuredAtMs = tMs;
    r.rawAdc = 0;
    return r;
}

void test_initial_state() {
    TEST_ASSERT_FALSE(gLed.isOn());
    TEST_ASSERT_EQUAL_INT(0, gLed.statusInt());
    TEST_ASSERT_EQUAL_STRING("manual", LedController::modeToString(gLed.mode()));
    TEST_ASSERT_EQUAL_STRING("init", LedController::sourceToString(gLed.lastSource()));
    TEST_ASSERT_FALSE(gLed.thresholdConfig().configured);
}

void test_idempotence_turn_on_off_vs_toggle() {
    // B2 : turnOn repete est idempotent (reste ON), toggle repete inverse l'etat a chaque appel
    gLed.turnOn(LedChangeSource::Api, 100);
    TEST_ASSERT_TRUE(gLed.isOn());
    gLed.turnOn(LedChangeSource::Api, 200);
    TEST_ASSERT_TRUE(gLed.isOn());

    gLed.turnOff(LedChangeSource::Api, 300);
    TEST_ASSERT_FALSE(gLed.isOn());
    gLed.turnOff(LedChangeSource::Api, 400);
    TEST_ASSERT_FALSE(gLed.isOn());

    gLed.toggle(LedChangeSource::Api, 500);
    TEST_ASSERT_TRUE(gLed.isOn());
    gLed.toggle(LedChangeSource::Api, 600);
    TEST_ASSERT_FALSE(gLed.isOn());
}

void test_threshold_greater_than_with_hysteresis() {
    gLed.configureThreshold(1, 28.0f, ThresholdCondition::GreaterThan, true, 1.0f, 100);
    TEST_ASSERT_EQUAL_STRING("auto", LedController::modeToString(gLed.mode()));

    // 27.5 <= 28.0 -> reste eteinte
    TEST_ASSERT_FALSE(gLed.evaluateSensorReading(makeValidReading(27.5f), 200));
    TEST_ASSERT_FALSE(gLed.isOn());

    // 28.4 > 28.0 -> s'allume
    TEST_ASSERT_TRUE(gLed.evaluateSensorReading(makeValidReading(28.4f), 300));
    TEST_ASSERT_TRUE(gLed.isOn());
    TEST_ASSERT_EQUAL_STRING("threshold", LedController::sourceToString(gLed.lastSource()));

    // 27.4 est dans la bande d'hysteresis [27.0, 28.0] -> reste allumee (pas de clignotement parasite)
    TEST_ASSERT_FALSE(gLed.evaluateSensorReading(makeValidReading(27.4f), 400));
    TEST_ASSERT_TRUE(gLed.isOn());

    // 26.8 < 27.0 -> s'eteint
    TEST_ASSERT_TRUE(gLed.evaluateSensorReading(makeValidReading(26.8f), 500));
    TEST_ASSERT_FALSE(gLed.isOn());
}

void test_threshold_less_than_luminosity_cover_scenario() {
    // Point de controle C : seuil de luminosite sous la valeur courante -> couvrir le capteur allume la LED
    gLed.configureThreshold(0, 200.0f, ThresholdCondition::LessThan, true, 10.0f, 100);

    gLed.evaluateSensorReading(makeValidReading(450.0f), 200);
    TEST_ASSERT_FALSE(gLed.isOn());

    // Capteur couvert : luminosite chute a 80 lux < 200 -> LED s'allume
    TEST_ASSERT_TRUE(gLed.evaluateSensorReading(makeValidReading(80.0f), 300));
    TEST_ASSERT_TRUE(gLed.isOn());

    // Capteur decouvert : luminosite remonte a 400 lux > 210 -> LED s'eteint
    TEST_ASSERT_TRUE(gLed.evaluateSensorReading(makeValidReading(400.0f), 400));
    TEST_ASSERT_FALSE(gLed.isOn());
}

void test_threshold_cross_mode() {
    gLed.configureThreshold(0, 300.0f, ThresholdCondition::Cross, true, 0.0f, 100);

    // Premier echantillon de reference : pas de bascule
    TEST_ASSERT_FALSE(gLed.evaluateSensorReading(makeValidReading(250.0f), 200));
    TEST_ASSERT_FALSE(gLed.isOn());

    // Franchissement montant 250 -> 350 : bascule ON
    TEST_ASSERT_TRUE(gLed.evaluateSensorReading(makeValidReading(350.0f), 300));
    TEST_ASSERT_TRUE(gLed.isOn());

    // Reste au-dessus (360) : pas de franchissement -> reste ON
    TEST_ASSERT_FALSE(gLed.evaluateSensorReading(makeValidReading(360.0f), 400));
    TEST_ASSERT_TRUE(gLed.isOn());

    // Franchissement descendant 360 -> 200 : bascule OFF
    TEST_ASSERT_TRUE(gLed.evaluateSensorReading(makeValidReading(200.0f), 500));
    TEST_ASSERT_FALSE(gLed.isOn());
}

void test_disconnected_sensor_never_triggers_threshold() {
    // S3 : une lecture invalide (capteur debranche) ne doit jamais commuter la LED en mode auto
    gLed.configureThreshold(0, 200.0f, ThresholdCondition::LessThan, true, 0.0f, 100);
    TEST_ASSERT_FALSE(gLed.evaluateSensorReading(makeDisconnectedReading(), 200));
    TEST_ASSERT_FALSE(gLed.isOn());
}

void test_manual_command_overrides_auto_mode_cleanly() {
    // C2 : une commande manuelle reprend la main (mode -> manual, enabled -> false) sans perdre le seuil
    gLed.configureThreshold(0, 200.0f, ThresholdCondition::LessThan, true, 0.0f, 100);
    gLed.evaluateSensorReading(makeValidReading(80.0f), 200);
    TEST_ASSERT_TRUE(gLed.isOn());
    TEST_ASSERT_EQUAL_STRING("auto", LedController::modeToString(gLed.mode()));

    // L'utilisateur force l'extinction via l'API ou le bouton physique
    gLed.turnOff(LedChangeSource::Button, 300);
    TEST_ASSERT_FALSE(gLed.isOn());
    TEST_ASSERT_EQUAL_STRING("manual", LedController::modeToString(gLed.mode()));
    TEST_ASSERT_EQUAL_STRING("button", LedController::sourceToString(gLed.lastSource()));
    TEST_ASSERT_TRUE(gLed.thresholdConfig().configured);
    TEST_ASSERT_FALSE(gLed.thresholdConfig().enabled);

    // Tant que le mode manuel est actif, une nouvelle mesure basse ne rallume pas la LED par surprise
    TEST_ASSERT_FALSE(gLed.evaluateSensorReading(makeValidReading(50.0f), 400));
    TEST_ASSERT_FALSE(gLed.isOn());

    // Reactivation explicite du mode auto
    TEST_ASSERT_TRUE(gLed.setAutoModeEnabled(true, 500));
    TEST_ASSERT_EQUAL_STRING("auto", LedController::modeToString(gLed.mode()));
    TEST_ASSERT_TRUE(gLed.evaluateSensorReading(makeValidReading(50.0f), 600));
    TEST_ASSERT_TRUE(gLed.isOn());
}

void test_clear_threshold_returns_to_manual() {
    gLed.configureThreshold(0, 500.0f, ThresholdCondition::GreaterThan, true, 0.0f, 100);
    gLed.clearThreshold(200);
    TEST_ASSERT_FALSE(gLed.thresholdConfig().configured);
    TEST_ASSERT_FALSE(gLed.thresholdConfig().enabled);
    TEST_ASSERT_EQUAL_STRING("manual", LedController::modeToString(gLed.mode()));
}

static int runUnitySuite() {
    UNITY_BEGIN();
    RUN_TEST(test_initial_state);
    RUN_TEST(test_idempotence_turn_on_off_vs_toggle);
    RUN_TEST(test_threshold_greater_than_with_hysteresis);
    RUN_TEST(test_threshold_less_than_luminosity_cover_scenario);
    RUN_TEST(test_threshold_cross_mode);
    RUN_TEST(test_disconnected_sensor_never_triggers_threshold);
    RUN_TEST(test_manual_command_overrides_auto_mode_cleanly);
    RUN_TEST(test_clear_threshold_returns_to_manual);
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
