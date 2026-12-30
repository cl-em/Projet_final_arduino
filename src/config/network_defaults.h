#ifndef NETWORK_DEFAULTS_H
#define NETWORK_DEFAULTS_H

// Inclusion conditionnelle de la configuration locale non versionnee.
// Permet au projet de compiler proprement meme depuis un clone Git vierge sans secret.
#if defined(__has_include)
  #if __has_include("wifi_config.h")
    #include "wifi_config.h"
    #define HAS_LOCAL_WIFI_CONFIG 1
  #elif __has_include("wifiConfig.h")
    #include "wifiConfig.h"
    #define HAS_LOCAL_WIFI_CONFIG 1
  #endif
#endif

#ifndef HAS_LOCAL_WIFI_CONFIG
  #define HAS_LOCAL_WIFI_CONFIG 0
#endif

#ifndef WIFI_SSID
  #define WIFI_SSID ""
#endif

#ifndef WIFI_PASSWORD
  #define WIFI_PASSWORD ""
#endif

#ifndef WIFI_AP_SSID
  #define WIFI_AP_SSID "TTGO-IoT-AP"
#endif

#ifndef WIFI_AP_PASSWORD
  #define WIFI_AP_PASSWORD ""
#endif

#ifndef OTA_PASSWORD
  #define OTA_PASSWORD ""
#endif

#endif // NETWORK_DEFAULTS_H
