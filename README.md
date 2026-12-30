# Projet Final IoT — Micrologiciel Embarqué TTGO T-Display (ESP32)

**HAI912I · Développement mobile avancé, IoT et embarqué** — Université de Montpellier (Faculté des Sciences, 2026–2027)  
Enseignant : Bachar Rima

---

## 1. Présentation et membres du groupe

Ce dépôt contient la **partie embarquée (micrologiciel Arduino / ESP32 et API REST)** du projet final HAI912I, conçue pour la carte **LilyGO TTGO T-Display (ESP32)** et intégrée avec l'application cliente de supervision Flutter.

### Membres du groupe (`AUTHORS`)

| Numéro étudiant | Prénom | Nom | Parcours |
| :--- | :--- | :--- | :--- |
| `22112854` | Nicolas | CANI | M2 IASD |
| `22203471` | Clément | JOIGNEAULT | M2 IASD |
| `22108781` | Hugo | HALABLIAN | M2 IASD |

### Fonctionnalités réalisées et conformité au barème

- **Découverte et lecture des capteurs (§2.1, A1, A2, S1, S3)** :
  - Acquisition non bloquante sur **ADC1** (compatible avec le Wi-Fi ESP32 actif) avec sur-échantillonnage et filtrage par moyenne tronquée (8 échantillons, rejet des pics parasites).
  - Capteur `0` (**Luminosité**, photorésistance LDR sur `GPIO 32`, unité `lux`, bornes `[0, 100000]`).
  - Capteur `1` (**Température**, thermistance NTC 10 kΩ $\beta = 3950\text{ K}$ sur `GPIO 33`, relation de Steinhart-Hart, unité `°C`, bornes `[-40, 125]`).
  - **Détection matérielle de capteur débranché ou hors plage (S3, Point de contrôle A)** : aucune division par zéro aux extrêmes ADC (`0` ou `4095`), aucun faux `0` renvoyé ; l'API expose `"valid": false`, `"status": "unavailable"` et `"value": null` tandis que l'écran TFT affiche `PAS DE MESURE`.
- **Horodatage hybride NTP + horloge monotone 64 bits (A1, A3)** :
  - Synchronisation UTC non bloquante via NTP (`pool.ntp.org`) lorsque le réseau Wi-Fi dispose d'Internet (`"clock_synced": true`, dates ISO-8601 `"2026-12-30T14:52:10Z"`).
  - Horloge monotone `uptime_ms` (`esp_timer_get_time()`, sans débordement 32 bits) fournissant en permanence `measured_at_ms` et `age_ms`, même en réseau local isolé ou Point d'Accès sans Internet (`"clock_synced": false`, `"measured_at": null`).
- **Pilotage de la LED et séparation explicite Manuel / Automatique (B1, B2, C1, C2, S4, S6)** :
  - Commandes **idempotentes** (`PUT /api/led` avec `{"on": true|false}`, `POST /api/led/on`, `POST /api/led/off`) et commande **non idempotente** (`POST /api/led/toggle`), renvoyant toutes l'état réel confirmé par la carte en JSON.
  - Trois modes de déclenchement par seuil : supérieur (`"gt"`), inférieur (`"lt"`) et bascule au franchissement (`"cross"`), avec **hystérésis** configurable anti-oscillation.
  - **Interaction claire entre seuil et commande manuelle (C2, B2)** : l'activation d'un seuil passe la LED en `"mode": "auto"`. Toute commande manuelle (via l'API REST ou via un appui long sur le bouton droit de la carte) reprend immédiatement la main en basculant `"mode": "manual"` (`"enabled": false`) tout en conservant les paramètres du seuil en mémoire, et expose `"last_source": "api" | "threshold" | "button" | "init"` pour la resynchronisation de l'écran client.
  - **Validation stricte côté carte avant application (C1, C2, S6)** : rejet en `400 Bad Request` (JSON mal formé, types invalides, seuil hors bornes physiques du capteur) ou `404 Not Found` (capteur inconnu) **sans jamais écraser la configuration précédente**.
- **Compatibilité multi-plateforme Web / Android / Bureau (Annexe §2 à §4, Bonus G2)** :
  - Support complet **CORS** sur toutes les réponses (`200`, `204`, `400`, `404`, `405`) et traitement universel des requêtes préalables **`OPTIONS` (`204 No Content`)** indispensable pour Flutter Web (Chrome).
  - Connexion Wi-Fi Station avec délai borné (15 s) et **repli automatique en Point d'Accès (`TTGO-IoT-AP`, IP `192.168.4.1`)** + annonce **mDNS (`http://ttgo.local/`)** + reconnexion périodique non bloquante.
- **Historique embarqué autonome (Bonus G1) & Contrat OpenAPI 3.1 (Annexe §5.3, Bonus G3)** :
  - Tampon circulaire borné en RAM (`360` mesures par capteur à intervalle de `5 s`, soit 30 minutes d'historique autonome même application Flutter fermée) exposé sur `GET /api/sensors/{id}/history`.
  - Spécification complète dans `api/openapi.yaml` et réponses de référence versionnées dans `api/examples/`.
- **Interface TFT sans scintillement & Zéro secret dans Git (§5.2, §6.2, F2)** :
  - Interface 5 écrans sur l'afficheur couleur ST7789 `240x135` rendue par double-buffering (`TFT_eSprite`), navigable via les boutons physiques.
  - Aucun mot de passe Wi-Fi ni secret dans le code ou l'historique Git (`src/config/wifi_config.example.h` fourni, `src/config/wifi_config.h` ignoré par `.gitignore` et bloqué par `git-hooks/pre-commit`).

---

## 2. Architecture du projet

L'architecture sépare strictement la **logique métier C++17 pure** (`src/domain/`, `src/utils/`), compilable et testable nativement sur PC sans matériel, des **adaptateurs matériels ESP32** (`src/services/`, `src/network/`, `src/core/`).

```text
Projet_final_arduino/
├── AUTHORS                                 # Membres du groupe (format tabulé officiel)
├── platformio.ini                          # Environnements ESP32 (lilygo-t-display) et tests natifs (native)
├── git-hooks/pre-commit                    # Garde-fou bloquant tout commit de wifi_config.h
├── api/
│   ├── openapi.yaml                        # Contrat formel OpenAPI 3.1.0 de la carte
│   └── examples/                           # Réponses JSON de référence (200, capteur débranché, 400, 404, historique)
├── src/
│   ├── main.cpp                            # Point d'entrée Arduino minimal (setup / loop)
│   ├── config/
│   │   ├── config.h                        # Brochage GPIO, constantes physiques ADC/NTC/LDR, périodes
│   │   ├── wifi_config.example.h           # Modèle de configuration Wi-Fi sans secret
│   │   └── network_defaults.h              # Inclusion conditionnelle sûre (__has_include) et valeurs de repli SoftAP
│   ├── domain/                             # Logique métier pure C++17 (zéro dépendance Arduino)
│   │   ├── SensorTypes.h                   # Structures typées SensorReading, SensorMetadata, SensorStatus
│   │   ├── SensorMath.h/.cpp               # Filtrage ADC, conversions LDR/Steinhart-Hart, détection débranchement
│   │   ├── LedController.h/.cpp            # Automate LED (Manual/Auto, hystérésis, gt/lt/cross, sources)
│   │   ├── ThresholdValidator.h/.cpp       # Validation stricte des seuils et bornes physiques par capteur
│   │   └── HistoryBuffer.h                 # Tampon circulaire borné O(1) pour l'historique autonome (Bonus G1)
│   ├── utils/
│   │   └── StringUtils.h/.cpp              # Parsing entier strict et routage dynamique /api/sensors/{id}[/history]
│   ├── services/                           # Adaptateurs matériels ESP32
│   │   ├── time/ClockService.h/.cpp        # Horloge hybride NTP UTC + esp_timer 64 bits
│   │   ├── sensors/                        # SensorService, LightService (GPIO 32), TempService (GPIO 33), SensorManager
│   │   ├── output/LedService.h/.cpp        # Synchronisation GPIO LED avec LedController
│   │   ├── input/ButtonService.h/.cpp      # Anti-rebond 50 ms et appui court / appui long 800 ms
│   │   └── display/DisplayService.h/.cpp   # Interface TFT 240x135 double-bufférisée (5 pages)
│   ├── network/
│   │   ├── wifi/WiFiManagerService.h/.cpp  # Wi-Fi STA + repli SoftAP + mDNS (ttgo.local)
│   │   ├── ota/OTAManager.h/.cpp           # Mise à jour firmware Over-The-Air
│   │   └── api/                            # Route, JsonSerializers, HandlerList, APIServer (CORS + OPTIONS)
│   └── core/
│       └── Application.h/.cpp              # Orchestrateur principal non bloquant
└── test/                                   # 5 suites de tests unitaires Unity (exécutables sur PC et sur carte)
    ├── test_sensor_math/
    ├── test_led_controller/
    ├── test_threshold_validator/
    ├── test_history_buffer/
    └── test_string_utils/
```

---

## 3. Montage matériel (TTGO T-Display ESP32)

> **Important (ESP32 Wi-Fi & ADC)** : Le convertisseur `ADC2` de l'ESP32 est désactivé dès que le Wi-Fi fonctionne. Les deux capteurs analogiques sont donc câblés sur **`ADC1`** (`GPIO 32` et `GPIO 33`) pour garantir des mesures stables pendant les requêtes HTTP.

| Composant | Broche TTGO | Détail du câblage |
| :--- | :--- | :--- |
| **Capteur de luminosité (ID `0`)** | `GPIO 32` (`ADC1_CH4`) | Pont diviseur `3.3V ── R_fixe (10 kΩ) ── GPIO 32 ── LDR ── GND` (ou inverse selon montage ; circuit ouvert/court-circuit détecté automatiquement) |
| **Capteur de température (ID `1`)** | `GPIO 33` (`ADC1_CH5`) | Pont diviseur `3.3V ── NTC 10 kΩ (β=3950 K) ── GPIO 33 ── R_fixe (10 kΩ) ── GND` |
| **LED commandée** | `GPIO 2` | `GPIO 2 ── Résistance 220 Ω ── Anode LED ── Cathode GND` |
| **Écran TFT ST7789 (135×240)** | Intégré (`GPIO 4, 5, 16, 18, 19, 23`) | Préconfiguré via `build_flags` dans `platformio.ini` |
| **Bouton Gauche / Bouton Droit** | Intégrés (`GPIO 0` / `GPIO 35`) | Navigation écrans (appui court) ; Pause/Actif Auto (appui long G) ; Toggle LED manuel (appui long D) |

---

## 4. Installation, configuration réseau et compilation

### 4.1. Prérequis

- **PlatformIO Core** (`pio`) ou **VS Code** avec l'extension officielle **PlatformIO IDE**.
- Dépendances gérées automatiquement par `platformio.ini` :
  - `bblanchon/ArduinoJson` `^6.21.3` (sérialisation et validation JSON)
  - `bodmer/TFT_eSPI` `^2.5.43` (pilote d'écran ST7789 et `TFT_eSprite`)

### 4.2. Configuration Wi-Fi (sans secret versionné)

1. Copiez le fichier modèle :
   ```bash
   cp src/config/wifi_config.example.h src/config/wifi_config.h
   ```
2. Éditez `src/config/wifi_config.h` avec le SSID et le mot de passe de votre réseau Wi-Fi **2.4 GHz** (box domestique ou partage de connexion téléphone).
3. *Fonctionnement sans configuration ou hors réseau* : si `src/config/wifi_config.h` n'est pas créé ou si le réseau Wi-Fi ne répond pas sous 15 secondes, la carte crée automatiquement son propre réseau Wi-Fi **`TTGO-IoT-AP`** et répond à l'adresse **`http://192.168.4.1/`** ainsi que **`http://ttgo.local/`**. L'adresse IP active est affichée en permanence en haut de l'écran TFT et sur le moniteur série (`115200 bauds`).

*(Optionnel)* Activez le hook Git anti-fuite de secret :
```bash
git config core.hooksPath git-hooks
```

### 4.3. Compiler, téléverser et superviser

```bash
# Compiler le micrologiciel ESP32
pio run -e lilygo-t-display

# Compiler et téléverser sur la carte TTGO T-Display connectée en USB
pio run -e lilygo-t-display --target upload

# Ouvrir le moniteur série (115200 bauds) pour lire les journaux et l'adresse IP
pio device monitor -b 115200
```

---

## 5. Contrat de l'API REST (Annexe §5 & Critère A1)

Toutes les routes renvoient `Content-Type: application/json; charset=utf-8` (et `204 No Content` sur `OPTIONS`) avec les en-têtes CORS :
- `Access-Control-Allow-Origin: *`
- `Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS`
- `Access-Control-Allow-Headers: Content-Type, Accept, Origin, X-Requested-With`

Le contrat complet au format **OpenAPI 3.1.0** se trouve dans [`api/openapi.yaml`](api/openapi.yaml) et les réponses JSON de référence dans [`api/examples/`](api/examples/).

| Méthode & Chemin | Corps envoyé | Réponse normale (`200`) | Erreurs possibles | Effet & Idempotence | Exemple |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `GET /api/info`<br>*(alias `/help`)* | Aucun | Métadonnées carte, IP, mode Wi-Fi (`STA`/`AP`), RSSI, horloge (`uptime_ms`, `clock_synced`, `timestamp`) et liste des routes | — | Lecture seule (idempotent) | [`info_200.json`](api/examples/info_200.json) |
| `GET /api/status`<br>*(alias `/status`)* | Aucun | Instantané atomique complet : `clock`, `led`, `threshold`, `sensors` | — | Lecture seule (idempotent) | [`status_200.json`](api/examples/status_200.json) |
| `GET /api/sensors`<br>*(alias `/sensor`)* | Aucun *(query opt. `?id=N` ou `?ids=0,1`)* | `{ "clock": {...}, "sensors": [...] }` avec `value` (`lux` / `°C`, ou `null` si débranché), `valid`, `status`, `measured_at`, `age_ms` | `400` (`id`/`ids` mal formé), `404` (`id` inconnu) | Lecture seule (idempotent) | [`sensors_200.json`](api/examples/sensors_200.json)<br>[`sensor_disconnected_200.json`](api/examples/sensor_disconnected_200.json) |
| `GET /api/sensors/{id}` | Aucun | Détail du capteur `{id}` + bornes `min_threshold`/`max_threshold` + `stats` (`min`, `max`, `samples`) | `400` (`{id}` non entier), `404` (capteur inexistant) | Lecture seule (idempotent) | [`sensor_0_200.json`](api/examples/sensor_0_200.json)<br>[`sensor_404.json`](api/examples/sensor_404.json) |
| `GET /api/sensors/{id}/history` | Aucun *(opt. `?limit=120&since_ms=0`)* | Série chronologique bornée enregistrée en continu par l'ESP32 (360 pts × 5 s = 30 min, avec trous `valid: false`) | `400` (`limit` hors `1..360`), `404` (capteur inconnu) | Lecture seule (idempotent, **Bonus G1**) | [`history_0_200.json`](api/examples/history_0_200.json) |
| `GET /api/led`<br>*(alias `/led`)* | Aucun | `{ "on": bool, "status": 0\|1, "mode": "manual"\|"auto", "last_source": "...", "updated_at_ms": ... }` | — | Lecture seule (idempotent) | [`led_200.json`](api/examples/led_200.json) |
| `PUT /api/led` | `{"on": true}` ou `{"on": false}` | Nouvel état confirmé de la LED (`mode` bascule en `"manual"`) | `400` (JSON invalide ou `on` non booléen) | Change la LED + passe en manuel (**idempotent**) | [`led_200.json`](api/examples/led_200.json) |
| `POST /api/led/on`<br>`POST /api/led/off`<br>*(alias `/led/on`, `/led/off`)* | Aucun | Nouvel état confirmé de la LED (`mode: "manual"`) | — | Allume / éteint la LED (**idempotent**) | [`led_200.json`](api/examples/led_200.json) |
| `POST /api/led/toggle`<br>*(alias `/led/toggle`)* | Aucun | Nouvel état inversé confirmé de la LED (`mode: "manual"`) | — | Inverse la LED (**non idempotent**) | [`led_200.json`](api/examples/led_200.json) |
| `GET /api/threshold`<br>*(alias `/led/threshold`)* | Aucun | Configuration active ou vide (`configured`, `enabled`, `mode`, `sensor_id`, `threshold`, `condition`, `hysteresis`) | — | Lecture seule (idempotent) | [`threshold_200.json`](api/examples/threshold_200.json) |
| `PUT /api/threshold`<br>*(et `POST`, alias `/led/threshold`)* | `{"sensor_id": 0, "threshold": 300.0, "condition": "lt", "enabled": true, "hysteresis": 5.0}` | Configuration validée et appliquée (`mode: "auto"` si `enabled: true`) + évaluation immédiate de la LED | `400` (JSON invalide, condition inconnue, **hors bornes physiques** avec `min`/`max`/`unit`), `404` (`sensor_id` inconnu) | Configure le seuil (**idempotent** ; conserve l'ancien seuil en cas d'erreur) | [`threshold_200.json`](api/examples/threshold_200.json)<br>[`threshold_400_out_of_bounds.json`](api/examples/threshold_400_out_of_bounds.json) |
| `DELETE /api/threshold`<br>*(alias `/led/threshold`)* | Aucun | Configuration réinitialisée (`configured: false`, `enabled: false`, `mode: "manual"`) | — | Supprime le seuil (**idempotent**) | — |

### Vérification rapide avec `curl` (Annexe §1 & §4.1)

```bash
# 1. Vérifier la requête préalable CORS OPTIONS (comme Chrome avant un PUT JSON)
curl -i -X OPTIONS http://<IP_CARTE>/api/led \
  -H "Origin: http://localhost:5000" \
  -H "Access-Control-Request-Method: PUT" \
  -H "Access-Control-Request-Headers: content-type"

# 2. Découvrir les capteurs et leurs mesures datées
curl -i http://<IP_CARTE>/api/sensors

# 3. Commander la LED en PUT JSON idempotent
curl -i -X PUT http://<IP_CARTE>/api/led \
  -H "Content-Type: application/json" \
  -d '{"on": true}'

# 4. Configurer un seuil automatique (allumer la LED si la luminosité passe sous 300 lux)
curl -i -X PUT http://<IP_CARTE>/api/threshold \
  -H "Content-Type: application/json" \
  -d '{"sensor_id": 0, "threshold": 300.0, "condition": "lt", "enabled": true, "hysteresis": 5.0}'

# 5. Tester le refus propre (400 Bad Request) sur un seuil hors bornes
curl -i -X PUT http://<IP_CARTE>/api/threshold \
  -H "Content-Type: application/json" \
  -d '{"sensor_id": 0, "threshold": -50.0, "condition": "lt"}'
```

---

## 6. Tests unitaires automatisés

Les 5 suites de tests unitaires couvrent la logique physique, la détection de capteur débranché (S3), l'automate LED Manuel/Auto et son idempotence (B2, C2), le validateur de seuils et ses bornes (C1, S6), le tampon circulaire d'historique (E1, G1) et le routeur/parseur strict :

- `test_sensor_math` : filtrage ADC anti-bruit, conversions LDR (`lux`) et Steinhart-Hart (`°C`), absence de division par zéro et invalidation (`valid = false`) aux extrêmes `0` et `4095`.
- `test_led_controller` : état initial, idempotence `turnOn`/`turnOff` vs `toggle`, modes `gt`/`lt`/`cross` avec bande d'hystérésis, immunité aux lectures invalides, reprise de main manuelle (`mode: "manual"`) sans perte du seuil enregistré.
- `test_threshold_validator` : seuils valides, codes legacy `0|1|2`, capteur inconnu (`404`), dépassements de bornes luminosité/température (`400` avec `min`/`max`), rejet `NaN` et hystérésis négative.
- `test_history_buffer` : rotation circulaire bornée en ordre chronologique, filtrage `since_ms` et `limit`, préservation des trous (`valid: false`).
- `test_string_utils` : parsing entier strict (rejet de `"abc"` ou `"12x"`), découpage CSV d'identifiants, routage `/api/sensors/{id}` et `/api/sensors/{id}/history`.

### Exécution sans carte (en natif sur PC)

```bash
pio test -e native
```

### Exécution embarquée sur la carte TTGO T-Display

```bash
pio test -e lilygo-t-display
```

---

## 7. Limites connues

- **Horloge temps réel (RTC)** : L'ESP32 ne possède pas de pile RTC sauvegardée. Lorsqu'il est connecté à un réseau sans accès Internet (ex. mode Point d'Accès `TTGO-IoT-AP`), `clock_synced` reste à `false` et `measured_at` vaut `null` ; l'application cliente doit alors s'appuyer sur `age_ms` / `measured_at_ms` et sa propre date de réception (conformément au critère **A3**).
- **HTTP non chiffré sur réseau local** : Le serveur embarqué écoute en HTTP sur le port `80` (les certificats TLS publics ne s'appliquent pas aux adresses IP privées changeantes `192.168.x.y`). Comme détaillé dans l'annexe (§4.1 et §4.2), la version Web de Flutter doit être servie en HTTP local et Android doit autoriser le trafic en clair vers le réseau local.
- **Étalonnage analogique** : Les formules LDR et NTC supposent des résistances séries de `10 kΩ` sous `3,3 V` (constantes ajustables dans [`src/config/config.h`](src/config/config.h)).
