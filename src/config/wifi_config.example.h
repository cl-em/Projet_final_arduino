#ifndef WIFI_CONFIG_EXAMPLE_H
#define WIFI_CONFIG_EXAMPLE_H

// ============================================================================
// EXEMPLE DE CONFIGURATION WIFI SANS SECRET (Rubrique §5.2 & §6.2)
// ============================================================================
// Instructions :
// 1. Copiez ce fichier sous le nom : src/config/wifi_config.h
// 2. Renseignez le SSID et le mot de passe de votre reseau Wi-Fi 2.4 GHz
//    (routeur domestique ou partage de connexion telephone).
// 3. Ne committez JAMAIS src/config/wifi_config.h (ignore par .gitignore).
//
// Note : Si aucun fichier wifi_config.h n'est present ou si le reseau Wi-Fi
// est indisponible au demarrage, la carte bascule automatiquement en mode
// Point d'Acces autonome (SoftAP, SSID "TTGO-IoT-AP", IP 192.168.4.1).
// ============================================================================

#define WIFI_SSID               "VOTRE_SSID_WIFI_2_4GHZ"
#define WIFI_PASSWORD           "VOTRE_MOT_DE_PASSE_WIFI"

// Point d'acces de secours (SoftAP) si le Wi-Fi principal est injoignable.
// Laisser WIFI_AP_PASSWORD vide ("") pour un point d'acces ouvert en TP,
// ou definir un mot de passe d'au moins 8 caracteres localement dans wifi_config.h.
#define WIFI_AP_SSID            "TTGO-IoT-AP"
#define WIFI_AP_PASSWORD        ""

// Mot de passe OTA optionnel (laisser vide "" pour desactiver l'authentification OTA en local)
#define OTA_PASSWORD            ""

#endif // WIFI_CONFIG_EXAMPLE_H
