#ifndef CONFIG_H
#define CONFIG_H

// ============================================================================
// Configuration materielle - Carte LilyGO TTGO T-Display (ESP32)
// ============================================================================

// Broches GPIO (ADC1 utilise pour compatibilite simultanee avec le Wi-Fi ESP32)
#define LED_PIN             2       // LED externe commandee (sortie numerique)
#define LIGHT_PIN           32      // Photoresistance LDR sur pont diviseur (ADC1_CH4)
#define TEMP_PIN            33      // Thermistance NTC 10k sur pont diviseur (ADC1_CH5)

// Ecran TFT ST7789 (135x240) et boutons physiques integres au TTGO T-Display
#define TFT_BL_PIN          4       // Retro-eclairage TFT
#define BUTTON_LEFT_PIN     0       // Bouton gauche (GPIO 0, actif a l'etat bas)
#define BUTTON_RIGHT_PIN    35      // Bouton droit (GPIO 35, actif a l'etat bas)

// ============================================================================
// Constantes electriques et physiques des capteurs
// ============================================================================
#define ADC_REFERENCE_VOLTAGE   3.3f
#define ADC_MAX_COUNTS          4095
#define ADC_DISCONNECT_LOW_RAW  8       // Seuil bas court-circuit / capteur absent
#define ADC_DISCONNECT_HIGH_RAW 4087    // Seuil haut circuit ouvert / capteur debranche
#define ADC_SAMPLES_COUNT       8       // Sur-echantillonnage anti-bruit ADC

// Capteur de luminosite (LDR + resistance fixe 10 kOhm)
#define LIGHT_SERIES_RESISTOR   10000.0f
#define LIGHT_LUX_COEFFICIENT   500000.0f
#define LIGHT_MIN_VALID_LUX     0.0f
#define LIGHT_MAX_VALID_LUX     100000.0f

// Capteur de temperature (Thermistance NTC 10 kOhm, Beta = 3950 K)
#define TEMP_SERIES_RESISTOR    10000.0f
#define THERMISTOR_NOMINAL_OHM  10000.0f
#define TEMPERATURE_NOMINAL_C   25.0f
#define THERMISTOR_B_COEFF      3950.0f
#define TEMP_MIN_VALID_C        -40.0f
#define TEMP_MAX_VALID_C        125.0f

// ============================================================================
// Cadencement non bloquant (millisecondes) et historique embarque (Bonus G1)
// ============================================================================
#define SENSOR_UPDATE_INTERVAL_MS   500UL     // Lecture capteurs (2 Hz)
#define LED_EVAL_INTERVAL_MS        250UL     // Evaluation automatique du seuil (4 Hz)
#define DISPLAY_UPDATE_INTERVAL_MS  500UL     // Rafraichissement ecran TFT (2 Hz)
#define HISTORY_SAMPLE_INTERVAL_MS  5000UL    // Enregistrement historique autonome (toutes les 5 s)
#define HISTORY_BUFFER_CAPACITY     360       // 360 points * 5 s = 30 minutes par capteur en RAM

// ============================================================================
// Reseau, API REST, mDNS et NTP
// ============================================================================
#define API_PORT                    80
#define MDNS_HOSTNAME               "ttgo"    // Accessible via http://ttgo.local/
#define WIFI_CONNECT_TIMEOUT_MS     15000UL   // Bascule en SoftAP apres 15 s d'echec STA
#define WIFI_RECONNECT_INTERVAL_MS  30000UL   // Tentative periodique non bloquante de reconnexion STA
#define NTP_SERVER_1                "pool.ntp.org"
#define NTP_SERVER_2                "time.nist.gov"
#define FIRMWARE_NAME               "TTGO-IoT-Supervision"
#define FIRMWARE_VERSION            "1.0.0"

#endif // CONFIG_H
