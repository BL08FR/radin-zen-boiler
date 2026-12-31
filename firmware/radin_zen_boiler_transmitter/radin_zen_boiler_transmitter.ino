/*
  Author: Nova (Muse Spark 1.3), written at the request of BL08FR.
  Date: December 31, 2026 (public version: normal Wi-Fi only,
  boiler offset 0.0, one-or-two MAX31865 modules choice added
  December 30, 2026 and locked to first setup on December 31,
  2026; first version December 14, 2026).
  Radin Zen Boiler - BOILER BOX (transmitter)
  Wemos D1 (ESP8266) + one or two PT100 probes + one or two
  MAX31865 modules (boiler thermowell, plus optional hot-water
  tank surface probe, December 15, 2026)

  - One or two modules (December 30, 2026, BL08FR's decision;
    locked to first setup on December 31, 2026): the builder
    chooses "boiler only" (one MAX31865 module, CS on D0) or
    "boiler + tank" (two modules, tank CS on D4) ONLY in the
    setup access-point portal, together with the Wi-Fi SSID
    and password (or the ESP-NOW-only skip choice), when no
    valid module-count record is stored yet. Validation stores
    the choice in EEPROM and restarts the box as a station.
    Once configured, the normal web page neither shows nor
    accepts a module-count change, exactly like the SSID: it
    only reads the temperatures and thresholds for the locked
    mode. Changing the module count later requires the
    deliberate physical factory reset described below, which
    also erases Wi-Fi, pairing and thresholds, then a new
    setup from a phone/computer connected to the box access
    point. Migration is conservative: a valid stored choice
    from an earlier public build is kept and locked as-is; an
    already configured build with no module-count record runs
    with the historical two-module default, also locked, until
    that factory reset. In one-module mode the tank module is
    never initialised nor read, there is no tank temperature
    and no tank sensor fault anywhere (web page, /json,
    ESP-NOW frame, house box display), the tank thresholds
    are hidden and not applied, and the house box second LCD
    line shows the boiler state instead of a tank line.
  - Reads the temperature(s) every 60 s: boiler probe in the existing
    thermowell, tank probe surface-mounted on the tank plug (25 mm
    diameter, in direct contact with the water inside; both cables
    about 2 m, 3-wire PT100 so cable resistance is compensated).
  - Serves an HTML page on the home Wi-Fi: http://<IP>/  and /json.
    The page shows an inline SVG boiler scene (no external resource)
    that follows the temperature: normal flame between the boiler
    thresholds, glowing embers and a freezing character below,
    huge flame and a fire truck above, grey boiler on sensor fault.
    It polls /json every 10 s, so it updates without reloading.
  - Sends each measurement via ESP-NOW to the house box (not through the router).
  - Wi-Fi credentials are NOT hard-coded by default. On first start (or
    after a deliberate physical reset, see below) the box opens its own
    access point named after the selected language ("Chaudiere-Config"
    in French, "Boiler-Config" in English); connect a phone/computer to it and
    open http://192.168.4.1/ to pick the home network and type its
    password. The credentials are stored in emulated EEPROM, then the
    box restarts as a normal Wi-Fi client.
  - The portal also offers "Skip Wi-Fi setup": that choice is stored
    persistently and the box then runs ESP-NOW only on
    FALLBACK_CHANNEL at every start, without reopening the portal.
    Only the physical reset jumper reopens the configuration.
  - A failed connection NEVER erases the stored credentials: an
    unplugged router only causes temporary failures, and ESP-NOW keeps
    running on the last known channel meanwhile. The only way to erase
    the credentials is deliberate and physical: at power-up, hold a
    jumper wire between GND and pin D2 (GPIO4) for the first second.
    The pin uses the ESP8266 internal pull-up, so no external resistor
    is needed and a floating pin reads high, never triggering a reset.
    (The first version read a 3V3 jumper with no pull-down: GPIO4 has
    no internal pull-down, the pin floated high, and the credentials
    were erased at every start on December 14, 2026. Hence the
    inverted logic.) Remove the jumper after the portal opens; it is
    only read once, at startup.
  - Pairing (December 15, 2026, problem spotted by BL08FR): no MAC
    address is hard-coded any more, so anyone can build this project
    without editing the code. The house box shows its own MAC on its
    screen while unpaired (alternating with the waiting message);
    type that MAC, in plain text, into the setup portal field next
    to the Wi-Fi settings. It is stored in EEPROM. The house box
    then learns this box MAC by itself from the first valid frame.
    Until paired, this box sends no ESP-NOW frame at all, so the
    house box keeps showing its MAC until it has been copied. The
    physical reset jumper (below) also erases the pairing.
  - Adjustable thresholds (December 16, 2026, problem spotted by
    BL08FR): the four alarm thresholds (boiler min/max, tank
    min/max) are no longer hard-coded. They are set with
    drop-down menus, both on the web page and in the setup
    portal (so an ESP-NOW-only user without Wi-Fi can set them
    too), stored in EEPROM on this box, and sent to the house
    box in every ESP-NOW frame; nothing is set on the house box.
    The menus make a gap under 5 C between min and max
    impossible to enter (the neighbouring threshold follows
    automatically, BL08FR's idea), and this box re-checks the
    values before storing them. Defaults: boiler 75/87 C,
    tank 50/100 C.
  - Public version (December 30, 2026): normal Wi-Fi only, the
    802.11b trial removed (measured on site: no gain), boiler
    offset BOILER_TEMP_OFFSET_C = 0.0.
  - Packet version 4 (December 30, 2026): the explicit
    moduleCount field (1 or 2) appended to the version 3
    layout. RE-FLASH BOTH BOXES when updating to this version:
    a house box still on older firmware rejects version 4
    frames (unknown size) and would show "link lost", while
    the new house box firmware still accepts versions 1 to 3,
    so re-flash the house box first, then this box.
  - Measurement only: no action on the boiler control or safety systems.

  NO library to install for this transmitter: the MAX31865 driver is the
  local tab "max31865_pt100.h", written for this project so the sketch does
  not depend on an IDE-installed library that could change one day. Keep
  max31865_pt100.h in the SAME folder as this .ino file: the Arduino IDE
  then opens it as a tab next to the sketch, and the #include below finds it.
  Arduino board: "LOLIN(WEMOS) D1 R2 & mini" (or D1 mini, depending on your board).

  Wiring, one or two MAX31865 modules on one software-SPI bus:
    Every module: VIN -> 3V3 (or 5V depending on the module), GND -> GND
                  CLK -> D5 (GPIO14)   SDO -> D6 (GPIO12)   SDI -> D7 (GPIO13)
    Boiler module CS -> D0 (GPIO16)   (always fitted)
    Tank   module CS -> D4 (GPIO2)    (only in two-module mode;
                                       leave D4 unconnected with
                                       a single module)
  D1/GPIO5 must NOT be used here: tested on the real board on
  December 15, 2026, initialising the second MAX31865 with CS on D1
  hangs the box at startup. D8/GPIO15 must NOT be used either once a
  powered module is connected: GPIO15 must be low at boot, but the
  module CS input pull-up drags it high and the box then boots only
  randomly (field test, December 22, 2026; D8 had only ever been
  validated with no module connected). D4/GPIO2 must be HIGH at boot,
  which is exactly the idle state of a chip select, and the module
  pull-up helps hold it there. D2 stays reserved for the Wi-Fi
  reset jumper. Only the selected module drives SDO, so sharing
  CLK/SDI/SDO is safe.
  PT100: set the module jumpers according to the number of probe wires
  (2/3/4 wires) and set the same value in PT100_WIRES below.
  RREF: 430.0 for a PT100 version of the MAX31865 module (resistor marked 4300).
         If your module is a PT1000 version (4301), it is not the right
         module for a PT100: flag it before wiring anything up.
*/

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>      // explicit, like the BasicOTA example: network-port discovery
#include <ArduinoOTA.h>
#include <espnow.h>
#include <string.h>
#include <EEPROM.h>           // emulated EEPROM (core library): stored Wi-Fi credentials
#include <DNSServer.h>        // core library: captive-portal DNS redirect
#include "max31865_pt100.h"   // local tab, same folder as this sketch

extern "C" {
#include <user_interface.h>   // wifi_set_channel(), wifi_promiscuous_enable()
}

// Stored-record types are defined here, before any function, on purpose:
// the Arduino prototype generator inserts function prototypes near the
// top of the sketch, so a type used in a function signature (for
// example storedWifiChecksum(const StoredWifi&)) must already be known
// there, otherwise compilation fails with "'StoredWifi' does not name
// a type". The EEPROM helper functions themselves stay further down.
struct StoredWifi {
  uint32_t magic;        // 0x57494649 = "WIFI"
  char     ssid[33];     // max 32 chars + NUL
  char     password[65]; // max 64 chars + NUL
  uint32_t checksum;     // sum of all previous bytes
};
static const uint32_t STORED_WIFI_MAGIC = 0x57494649UL;

struct StoredSkip {
  uint32_t magic;     // 0x4E4F5749 = "NOWI"
  uint32_t checksum;  // magic ^ 0xA5A5A5A5
};
static const uint32_t STORED_SKIP_MAGIC = 0x4E4F5749UL;
static const int STORED_SKIP_OFFSET = 256;

// Paired house-box MAC, stored in EEPROM (pairing, December 15,
// 2026): entered in plain text in the setup portal, never in code.
struct StoredPeer {
  uint32_t magic;        // 0x50454552 = "PEER"
  uint8_t  mac[6];       // house box MAC
  uint8_t  reserved[2];
  uint32_t checksum;     // sum of all previous bytes
};
static const uint32_t STORED_PEER_MAGIC = 0x50454552UL;
static const int STORED_PEER_OFFSET = 320;

// Adjustable alarm thresholds, stored in EEPROM (December 16,
// 2026): boiler min/max and tank min/max, whole degrees Celsius.
// Set from the web page or the setup portal drop-down menus,
// never in code, and sent to the house box in every frame.
struct StoredThresholds {
  uint32_t magic;        // 0x54485253 = "THRS"
  uint8_t  boilerLow;    // boiler LOW threshold, degrees C
  uint8_t  boilerHigh;   // boiler HIGH threshold, degrees C
  uint8_t  tankLow;      // tank LOW threshold, degrees C
  uint8_t  tankHigh;     // tank HIGH threshold, degrees C
  uint8_t  reserved[4];
  uint32_t checksum;     // sum of all previous bytes
};
static const uint32_t STORED_THRESHOLDS_MAGIC = 0x54485253UL;
static const int STORED_THRESHOLDS_OFFSET = 384;

// One-or-two MAX31865 modules choice, stored in EEPROM
// (December 30, 2026; setup-only since December 31, 2026):
// 1 = boiler only, 2 = boiler + tank. Set only in the setup
// access-point portal before a valid record exists, never in
// code and never from the normal station web page.
struct StoredModuleCount {
  uint32_t magic;        // 0x4D4F4443 = "MODC"
  uint8_t  moduleCount;  // 1 or 2
  uint8_t  reserved[3];
  uint32_t checksum;     // sum of all previous bytes
};
static const uint32_t STORED_MODULE_COUNT_MAGIC = 0x4D4F4443UL;
// EEPROM map (512-byte page): Wi-Fi record at 0 (106 bytes),
// skip record at 256, pairing record at 320, thresholds at 384,
// module count at 448. No overlap, room to spare after each.
static const int STORED_MODULE_COUNT_OFFSET = 448;


// ---------------- CONFIGURATION (to be filled in locally by BL08FR) ------------
// Web page and Wi-Fi setup portal language: set LANGUAGE_FR to 1
// for French, or LANGUAGE_EN to 1 for English (exactly one of
// them). The version delivered to BL08FR defaults to French, after
// he found the setup portal in English on first startup
// (December 15, 2026); switching stays a one-line change here for
// the future public release. The serial monitor diagnostic stays
// in English.
#define LANGUAGE_FR 1
#define LANGUAGE_EN 0

// Display unit for the web page: set TEMP_UNIT_C to 1 for
// Celsius, or TEMP_UNIT_F to 1 for Fahrenheit (exactly one of
// them). Celsius by default for BL08FR; added December 15, 2026
// at his request. Conversion is display-only: measurements,
// /json, ESP-NOW packet and all thresholds stay in Celsius.
#define TEMP_UNIT_C 1
#define TEMP_UNIT_F 0
#if TEMP_UNIT_F
#define TXT_UNIT "&deg;F"
#define TXT_UNIT_JS "\u00b0F"
#define TXT_UF_JS "1"
#else
#define TXT_UNIT "&deg;C"
#define TXT_UNIT_JS "\u00b0C"
#define TXT_UF_JS "0"
#endif

#if LANGUAGE_FR
#define TXT_PENDING   "première mesure en attente"
#define TXT_FAULT     "DÉFAUT SONDE"
#define TXT_LOW       "BAS - recharger"
#define TXT_HIGH      "HAUT"
#define TXT_NORMAL    "normal"
#define TXT_LANG      "fr"
#define TXT_TITLE     "Radin Zen Boiler"
#define TXT_STATE     "État"
#define TXT_THRESHOLDS "seuils"
#define TXT_MEASURE   "Mesure n° "
#define TXT_CHANNEL   "canal Wi-Fi"
#define TXT_BOILER    "Chaudière"
#define TXT_TANK      "Ballon d'eau chaude"
#define TXT_TANK_FAULT "DÉFAUT SONDE BALLON"
#define TXT_TANK_LOW   "BALLON BAS"
#define TXT_TANK_HIGH  "BALLON HAUT"
#define TXT_TANK_NORMAL "ballon normal"
#define TXT_PORTAL_AP "Chaudiere-Config"
#define TXT_CFG_TITLE "Configuration Wi-Fi chaudière"
#define TXT_CFG_INTRO "Choisissez le réseau Wi-Fi de la maison, tapez son mot de passe, puis validez. Le boîtier redémarrera en mode client."
#define TXT_CFG_NETWORK "Réseau Wi-Fi"
#define TXT_CFG_MANUAL "ou nom du réseau (si absent de la liste)"
#define TXT_CFG_PASS "Mot de passe Wi-Fi"
#define TXT_CFG_SAVE "Enregistrer et redémarrer"
#define TXT_CFG_SAVED "Enregistré. Le boîtier redémarre et se connecte à votre réseau."
#define TXT_CFG_BAD "Nom de réseau ou mot de passe invalide. Revenez en arrière et réessayez."
#define TXT_CFG_SKIP "Passer la configuration (ESP-NOW seul, sans Wi-Fi)"
#define TXT_CFG_SKIPPED "Choix enregistré : ESP-NOW seul, sans Wi-Fi. Le boîtier redémarre. Seul le fil de réinitialisation rouvrira cette page."
#define TXT_CFG_MAC "Adresse MAC du boîtier maison (affichée sur son écran tant qu'il n'est pas appairé)"
#define TXT_CFG_MAC_HINT "Exemple : A1:B2:C3:D4:E5:F6 (les deux-points sont facultatifs)"
#define TXT_CFG_OWN_MAC "Adresse MAC de ce boîtier chaudière : "
#define TXT_CFG_BAD_MAC "Adresse MAC du boîtier maison invalide ou manquante. Revenez en arrière et vérifiez-la sur l'écran du boîtier maison."
#define TXT_CFG_PASS_KEEP "Mot de passe Wi-Fi (laisser vide pour garder celui déjà enregistré)"
#define TXT_THR_TITLE "Seuils d'alarme"
#define TXT_THR_BOILER_MIN "Chaudière minimum"
#define TXT_THR_BOILER_MAX "Chaudière maximum"
#define TXT_THR_TANK_MIN "Ballon minimum"
#define TXT_THR_TANK_MAX "Ballon maximum"
#define TXT_THR_HINT "Écart d'au moins 5 °C entre minimum et maximum : le seuil voisin suit automatiquement si besoin."
#define TXT_THR_SAVE "Enregistrer les seuils"
#define TXT_CFG_BAD_THRESHOLDS "Seuils invalides. Revenez en arrière et vérifiez les valeurs."
#define TXT_MODULE_TITLE "Modules de mesure MAX31865"
#define TXT_MODULE_ONE "1 module : chaudière seule"
#define TXT_MODULE_TWO "2 modules : chaudière + ballon d'eau chaude"
#define TXT_MODULE_HINT "Choix de première configuration, verrouillé après validation : pour le changer ensuite, réinitialisation physique complète puis nouveau portail. Avec 1 module, aucun module ballon n'est lu : pas de température ballon, pas de défaut sonde ballon, seuils ballon masqués et non appliqués."
#define TXT_CFG_BAD_MODULE_COUNT "Nombre de modules invalide. Revenez en arrière et vérifiez le choix."
#else
#define TXT_PENDING   "first measurement pending"
#define TXT_FAULT     "SENSOR FAULT"
#define TXT_LOW       "LOW - reload"
#define TXT_HIGH      "HIGH"
#define TXT_NORMAL    "normal"
#define TXT_LANG      "en"
#define TXT_TITLE     "Radin Zen Boiler"
#define TXT_STATE     "State"
#define TXT_THRESHOLDS "thresholds"
#define TXT_MEASURE   "Measurement no. "
#define TXT_CHANNEL   "Wi-Fi channel"
#define TXT_BOILER    "Boiler"
#define TXT_TANK      "Hot water tank"
#define TXT_TANK_FAULT "TANK SENSOR FAULT"
#define TXT_TANK_LOW   "TANK LOW"
#define TXT_TANK_HIGH  "TANK HIGH"
#define TXT_TANK_NORMAL "tank normal"
#define TXT_PORTAL_AP "Boiler-Config"
#define TXT_CFG_TITLE "Boiler Wi-Fi setup"
#define TXT_CFG_INTRO "Pick the home Wi-Fi network, type its password, then save. The box will restart as a Wi-Fi client."
#define TXT_CFG_NETWORK "Wi-Fi network"
#define TXT_CFG_MANUAL "or network name (if not in the list)"
#define TXT_CFG_PASS "Wi-Fi password"
#define TXT_CFG_SAVE "Save and restart"
#define TXT_CFG_SAVED "Saved. The box is restarting and joining your network."
#define TXT_CFG_BAD "Invalid network name or password. Go back and try again."
#define TXT_CFG_SKIP "Skip Wi-Fi setup (ESP-NOW only, no Wi-Fi)"
#define TXT_CFG_SKIPPED "Choice saved: ESP-NOW only, no Wi-Fi. The box is restarting. Only the reset jumper will reopen this page."
#define TXT_CFG_MAC "House box MAC address (shown on its screen while unpaired)"
#define TXT_CFG_MAC_HINT "Example: A1:B2:C3:D4:E5:F6 (colons are optional)"
#define TXT_CFG_OWN_MAC "This boiler box MAC address: "
#define TXT_CFG_BAD_MAC "House box MAC address invalid or missing. Go back and check it on the house box screen."
#define TXT_CFG_PASS_KEEP "Wi-Fi password (leave empty to keep the stored one)"
#define TXT_THR_TITLE "Alarm thresholds"
#define TXT_THR_BOILER_MIN "Boiler minimum"
#define TXT_THR_BOILER_MAX "Boiler maximum"
#define TXT_THR_TANK_MIN "Tank minimum"
#define TXT_THR_TANK_MAX "Tank maximum"
#define TXT_THR_HINT "At least 5 °C between minimum and maximum: the neighbouring threshold follows automatically when needed."
#define TXT_THR_SAVE "Save thresholds"
#define TXT_CFG_BAD_THRESHOLDS "Invalid thresholds. Go back and check the values."
#define TXT_MODULE_TITLE "MAX31865 measurement modules"
#define TXT_MODULE_ONE "1 module: boiler only"
#define TXT_MODULE_TWO "2 modules: boiler + hot water tank"
#define TXT_MODULE_HINT "First-setup choice, locked after saving: changing it later requires a full physical reset and a new setup portal. With 1 module, no tank module is read: no tank temperature, no tank sensor fault, tank thresholds hidden and not applied."
#define TXT_CFG_BAD_MODULE_COUNT "Invalid module count. Go back and check the choice."
#endif
// Wi-Fi credentials normally come from the setup portal and are stored
// in emulated EEPROM: nothing to fill in here. The hard-coded pair below
// is only an optional fallback for bench testing: set
// USE_HARDCODED_WIFI to 1 AND fill both values to use it when no stored
// credentials exist. Note: with the fallback enabled, the physical
// reset erases the stored credentials but the box would fall back to
// these hard-coded ones instead of opening the portal.
#define USE_HARDCODED_WIFI 0
static const char* HARDCODED_SSID     = "";
static const char* HARDCODED_PASSWORD = "";
static const uint8_t FALLBACK_CHANNEL = 6;  // portal / router not found at startup
// Setup access point name follows the selected language:
// "Chaudiere-Config" in French, "Boiler-Config" in English
// (requested by BL08FR on December 15, 2026).
static const char* PORTAL_AP_NAME = TXT_PORTAL_AP;
// ---- Adjustable alarm thresholds (December 16, 2026) ----
// Agreed with BL08FR: four thresholds, set with drop-down menus
// on the web page AND in the setup portal, stored in EEPROM on
// this box and sent to the house box in every ESP-NOW frame.
// Ranges and defaults below are the only hard-coded numbers;
// the values actually in use are the four variables under them,
// loaded from EEPROM at startup (defaults when nothing valid
// is stored). Whole degrees Celsius internally, always; the
// menus only convert their labels when Fahrenheit is selected.
static const int BOILER_THRESHOLD_MIN_C = 60;   // boiler menu range
static const int BOILER_THRESHOLD_MAX_C = 110;
static const int TANK_THRESHOLD_MIN_C   = 20;   // tank menu range
static const int TANK_THRESHOLD_MAX_C   = 100;
static const int THRESHOLD_MIN_GAP_C    = 5;    // min/max gap, at least
static const int BOILER_LOW_DEFAULT_C   = 75;   // factory defaults
static const int BOILER_HIGH_DEFAULT_C  = 87;
static const int TANK_LOW_DEFAULT_C     = 50;
static const int TANK_HIGH_DEFAULT_C    = 100;

// Thresholds currently in use (degrees C), replaced by the
// stored values at startup when a valid EEPROM record exists.
static int boilerLowC  = BOILER_LOW_DEFAULT_C;
static int boilerHighC = BOILER_HIGH_DEFAULT_C;
static int tankLowC    = TANK_LOW_DEFAULT_C;
static int tankHighC   = TANK_HIGH_DEFAULT_C;

// One-or-two modules choice currently in use (December 30,
// 2026): 1 = boiler only, 2 = boiler + tank. Replaced by the
// stored value at startup when a valid EEPROM record exists.
// Default 2 keeps existing two-module builds unchanged.
// moduleCountStored distinguishes "choice already made and
// locked" from a first setup still allowed to ask. It is
// deliberately not inferred from Wi-Fi alone: an older,
// already configured build may have Wi-Fi and pairing but no
// module-count record, in which case the two-module default
// is used and the portal selector is shown only if that box
// nevertheless reaches the setup portal (for example while
// unpaired); a configured station never offers the change.
static const int MODULE_COUNT_DEFAULT = 2;
static int moduleCount = MODULE_COUNT_DEFAULT;
static bool moduleCountStored = false;
static bool tankEnabled() { return moduleCount == 2; }
// Physical credential reset: jumper GND -> D2 (GPIO4) held at power-up,
// read with the internal pull-up (INPUT_PULLUP), so no external
// resistor is needed. D2/GPIO4 is free on this box (MAX31865 modules use
// D0/D4/D5/D6/D7) and, unlike GPIO0/GPIO2/GPIO15, its level at boot does
// not select the boot mode, so holding it at GND cannot prevent the
// sketch from starting. Inverted logic on purpose: GPIO4 has an
// internal pull-up but no internal pull-down on the ESP8266; the first
// version read a 3V3 jumper on a floating pin, which read high by
// itself and erased the credentials at every start (field bug,
// December 14, 2026). With the pull-up, an unconnected pin reads high
// and only a deliberate GND jumper reads low.
static const uint8_t RESET_PIN = D2;

// ESP-NOW destination: the paired house box MAC, loaded from
// EEPROM at startup (pairing, December 15, 2026). Nothing is
// hard-coded here any more: a hard-coded MAC would make the
// project unusable for anyone else (problem spotted by BL08FR).
// Unicast is required: field test (December 14, 2026), broadcast
// frames never arrived at the house box (rx=0), unicast works.
// While unpaired (peerPaired false) no frame is sent at all, so
// the house box keeps alternating its MAC on its screen until
// that MAC has been typed into this box setup portal.
static uint8_t PEER_MAC[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
static bool peerPaired = false;   // true once PEER_MAC came from EEPROM

#define PT100_WIRES MAX31865_3WIRE   // MAX31865_2WIRE / _3WIRE / _4WIRE depending on your probe
static const float RREF     = 430.0f;  // PT100 module
static const float RNOMINAL = 100.0f;  // PT100 = 100 ohm at 0 C

// Boiler temperature calibration offset, in degrees Celsius
// (December 28, 2026, BL08FR's idea). The official/public value
// is 0.0: nobody can know in advance what correction a given
// boiler, thermowell and probe will need. Compare the web page
// with the boiler's own gauge at a stable temperature, then set
// this to the observed difference (positive if this box reads
// low, negative if it reads high). The offset is applied to the
// boiler measurement before the web page, /json, the ESP-NOW
// frame and the alarm thresholds, so every display and every
// alarm uses the corrected temperature. The tank probe is not
// corrected here. A personal build can override the value at
// compile time without changing the official source, for
// example: -DBOILER_TEMP_OFFSET_C=3.0f
#ifndef BOILER_TEMP_OFFSET_C
#define BOILER_TEMP_OFFSET_C 0.0f
#endif

static const unsigned long MEASURE_MS = 60000UL;  // 1 measurement / minute
// Fast resend (idea from BL08FR, December 15, 2026): while the
// house box does not acknowledge (ESP-NOW "no ack", e.g. it is
// still searching for the right channel), resend the last packet
// every 5 seconds instead of waiting a minute, so the receiver only
// needs a few seconds of listening per channel to find us. Back
// to the one-minute rhythm as soon as an ack comes back. The box
// is mains powered and a frame is tiny, so 1 frame/5 s is a
// negligible radio load; no time limit is needed, and keeping it
// up guarantees the receiver eventually lands on our channel.
static const unsigned long FAST_RESEND_MS = 5000UL;  // resend period without ack
static const unsigned long WIFI_RETRY_MS = 30000UL;  // reconnect attempt period
static const unsigned long HEARTBEAT_MS = 10000UL;   // serial heartbeat period
// ----------------------------------------------------------------------------

static const uint32_t PACKET_MAGIC = 0x4741534FUL;  // "GASO", filters out foreign frames

// Packet version 4 (December 30, 2026): version 3 layout plus
// the explicit moduleCount field (1 = boiler only, 2 = boiler
// + tank) appended at the end. Version 3 (December 16, 2026)
// was the version 2 layout plus the four adjustable
// thresholds, so the house box always alarms on the values
// set here and nothing is set on the house box itself. The
// new house box firmware accepts versions 1 (boiler only),
// 2 (boiler + tank, its own default thresholds), 3 and 4.
// A house box still on older firmware rejects version 4
// frames (unknown size) until it is updated, so BOTH boxes
// must be re-flashed when updating: house box first, then
// this box, to avoid a "link lost" gap in between. In
// one-module mode tankTempC is NaN, tankOk and tankFault are
// 0 and the tank thresholds still ride along (stored values,
// kept for a later return to two modules) but the house box
// must not apply them: moduleCount == 1 governs.
static const uint8_t PACKET_VERSION = 4;

struct __attribute__((packed)) Packet {
  uint32_t magic;
  uint8_t  version;    // PACKET_VERSION
  float    tempC;      // boiler temperature
  uint8_t  sensorOk;   // 1 = valid boiler measurement, 0 = probe fault
  uint8_t  fault;      // boiler MAX31865 fault code
  float    tankTempC;  // hot-water tank temperature
  uint8_t  tankOk;     // 1 = valid tank measurement, 0 = probe fault
  uint8_t  tankFault;  // tank MAX31865 fault code
  uint32_t seq;
  uint8_t  channel;
  uint8_t  boilerLow;   // thresholds in use, whole degrees C (v3)
  uint8_t  boilerHigh;
  uint8_t  tankLow;     // stored values; ignored if moduleCount == 1
  uint8_t  tankHigh;
  uint8_t  moduleCount; // 1 = boiler only, 2 = boiler + tank (v4)
};

// One or two MAX31865 modules on one shared software-SPI bus
// (rtdTank is only initialised and read in two-module mode)
// (SDI=D7, SDO=D6, CLK=D5, see max31865_pt100.h), told apart by
// chip select: boiler CS=D0, tank CS=D4 (GPIO2, high at boot like
// an idle chip select). D1/GPIO5 hangs the box at startup with the
// second module (tested December 15, 2026) and D8/GPIO15 is dragged
// high at boot by the powered module, giving random boot failures
// (tested December 22, 2026); D2 stays reserved for the reset jumper.
static Max31865Pt100 rtdBoiler(D0, D7, D6, D5);
static Max31865Pt100 rtdTank(D4, D7, D6, D5);
static ESP8266WebServer server(80);

static uint8_t broadcastMac[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

// Unicast to the paired house box. Broadcast is only a placeholder
// peer registration while unpaired; no frame is sent in that state.
static bool unicastConfigured() {
  return peerPaired;
}
static uint8_t* peerMac() {
  return unicastConfigured() ? PEER_MAC : broadcastMac;
}
static uint8_t  currentChannel = FALLBACK_CHANNEL;
static bool     peerAdded = false;
static bool     otaStarted = false;
static uint32_t seqCounter = 0;

static float    lastTempC = NAN;
static bool     lastSensorOk = false;
static uint8_t  lastFault = 0;
static float    lastTankTempC = NAN;
static bool     lastTankOk = false;
static uint8_t  lastTankFault = 0;
static unsigned long lastMeasureAt = 0;
static Packet   lastPacket;              // last packet sent, for fast resend
static bool     haveLastPacket = false;
static volatile bool lastSendAcked = true;  // set by the ESP-NOW send callback
static unsigned long lastFastResendAt = 0;
static uint32_t fastResendCount = 0;     // resends since the ack was lost
static unsigned long lastWifiTryAt = 0;
static unsigned long lastHeartbeatAt = 0;
static bool     firstMeasureDone = false;
static bool     portalMode = false;        // setup access point active
static bool     espnowOnlyMode = false;    // persistent "skip Wi-Fi" choice
static bool     restartPending = false;    // restart after saving credentials
static unsigned long restartAt = 0;
static char     storedSsid[33] = "";       // credentials in use (EEPROM or fallback)
static char     storedPassword[65] = "";
static DNSServer dnsServer;

// ---------------- Stored Wi-Fi credentials (emulated EEPROM) ----------------
// Choice: emulated EEPROM from the ESP8266 core. It needs no extra
// installed library (same autonomy goal as the local MAX31865 driver),
// no filesystem formatting, and the data is tiny and fixed-size.
// LittleFS would also work but is heavier machinery for 100 bytes.
// Layout: magic + SSID + password + simple checksum, so a blank or
// half-written EEPROM is detected and treated as "not configured".

static uint32_t storedWifiChecksum(const StoredWifi& w) {
  const uint8_t* b = (const uint8_t*)&w;
  uint32_t sum = 0;
  for (size_t i = 0; i < offsetof(StoredWifi, checksum); i++) sum += b[i];
  return sum;
}

// Loads stored credentials into storedSsid/storedPassword.
// Returns true only if a valid record was found. Never erases anything:
// a failed Wi-Fi connection must not destroy the configuration (an
// unplugged router is a temporary failure, not a reset request).
static bool loadStoredWifi() {
  EEPROM.begin(512);
  StoredWifi w;
  EEPROM.get(0, w);
  EEPROM.end();
  if (w.magic != STORED_WIFI_MAGIC) return false;
  if (w.checksum != storedWifiChecksum(w)) return false;
  w.ssid[32] = '\0';
  w.password[64] = '\0';
  if (w.ssid[0] == '\0') return false;
  strncpy(storedSsid, w.ssid, sizeof(storedSsid) - 1);
  strncpy(storedPassword, w.password, sizeof(storedPassword) - 1);
  return true;
}

static void saveStoredWifi(const char* ssid, const char* password) {
  StoredWifi w;
  memset(&w, 0, sizeof(w));
  w.magic = STORED_WIFI_MAGIC;
  strncpy(w.ssid, ssid, sizeof(w.ssid) - 1);
  strncpy(w.password, password, sizeof(w.password) - 1);
  w.checksum = storedWifiChecksum(w);
  EEPROM.begin(512);
  EEPROM.put(0, w);
  EEPROM.commit();
  EEPROM.end();
}

// Erases the stored credentials. Called ONLY from the deliberate
// physical reset (GND jumper on RESET_PIN at power-up), never from
// connection-failure handling.
static void eraseStoredWifi() {
  EEPROM.begin(512);
  for (size_t i = 0; i < sizeof(StoredWifi); i++) EEPROM.write(i, 0);
  EEPROM.commit();
  EEPROM.end();
  storedSsid[0] = '\0';
  storedPassword[0] = '\0';
}

// Persistent "skip Wi-Fi setup" choice, stored as a separate small
// record after the credentials record, so the two never interfere.
// When set, the box runs ESP-NOW only on FALLBACK_CHANNEL at every
// start and does NOT reopen the portal. Only the physical reset
// jumper clears it (together with the credentials).

static bool loadSkipWifi() {
  EEPROM.begin(512);
  StoredSkip k;
  EEPROM.get(STORED_SKIP_OFFSET, k);
  EEPROM.end();
  return k.magic == STORED_SKIP_MAGIC &&
         k.checksum == (STORED_SKIP_MAGIC ^ 0xA5A5A5A5UL);
}

static void saveSkipWifi() {
  StoredSkip k;
  k.magic = STORED_SKIP_MAGIC;
  k.checksum = STORED_SKIP_MAGIC ^ 0xA5A5A5A5UL;
  EEPROM.begin(512);
  EEPROM.put(STORED_SKIP_OFFSET, k);
  EEPROM.commit();
  EEPROM.end();
}

static void eraseSkipWifi() {
  EEPROM.begin(512);
  for (size_t i = 0; i < sizeof(StoredSkip); i++)
    EEPROM.write(STORED_SKIP_OFFSET + i, 0);
  EEPROM.commit();
  EEPROM.end();
}


// ---------------- Paired house-box MAC (emulated EEPROM) ----------------
// Pairing (December 15, 2026): the house box MAC is typed in plain
// text in the setup portal and stored here, so nobody has to edit
// or recompile this sketch to build the project. Layout mirrors
// the Wi-Fi record: magic + MAC + checksum, at its own offset so
// the Wi-Fi and skip records are never disturbed. Every EEPROM
// access in this sketch uses begin(512): the records live at
// offsets 0, 256 and 320 in the same 512-byte emulated page.

static uint32_t storedPeerChecksum(const StoredPeer& p) {
  const uint8_t* b = (const uint8_t*)&p;
  uint32_t sum = 0;
  for (size_t i = 0; i < offsetof(StoredPeer, checksum); i++) sum += b[i];
  return sum;
}

static bool macLooksValid(const uint8_t mac[6]) {
  bool allZero = true, allOnes = true;
  for (int i = 0; i < 6; i++) {
    if (mac[i] != 0x00) allZero = false;
    if (mac[i] != 0xFF) allOnes = false;
  }
  // Reject empty, broadcast and multicast (low bit of first octet).
  return !allZero && !allOnes && (mac[0] & 0x01) == 0;
}

// Loads the paired house-box MAC into PEER_MAC. Returns true only
// if a valid record was found. Never erases anything.
static bool loadStoredPeer() {
  EEPROM.begin(512);
  StoredPeer p;
  EEPROM.get(STORED_PEER_OFFSET, p);
  EEPROM.end();
  if (p.magic != STORED_PEER_MAGIC) return false;
  if (p.checksum != storedPeerChecksum(p)) return false;
  if (!macLooksValid(p.mac)) return false;
  memcpy(PEER_MAC, p.mac, 6);
  peerPaired = true;
  return true;
}

static void saveStoredPeer(const uint8_t mac[6]) {
  StoredPeer p;
  memset(&p, 0, sizeof(p));
  p.magic = STORED_PEER_MAGIC;
  memcpy(p.mac, mac, 6);
  p.checksum = storedPeerChecksum(p);
  EEPROM.begin(512);
  EEPROM.put(STORED_PEER_OFFSET, p);
  EEPROM.commit();
  EEPROM.end();
  memcpy(PEER_MAC, mac, 6);
  peerPaired = true;
}

// Erases the pairing. Called ONLY from the deliberate physical
// reset, together with the Wi-Fi credentials and the skip choice.
static void eraseStoredPeer() {
  EEPROM.begin(512);
  for (size_t i = 0; i < sizeof(StoredPeer); i++)
    EEPROM.write(STORED_PEER_OFFSET + i, 0);
  EEPROM.commit();
  EEPROM.end();
  memset(PEER_MAC, 0xFF, 6);
  peerPaired = false;
}

// ---------------- Adjustable thresholds (emulated EEPROM) ----------------
// Same pattern as the other records: magic + values + checksum
// at its own offset (384), so the Wi-Fi, skip and pairing
// records are never disturbed. The drop-down menus already make
// an invalid combination impossible to enter; the check below
// is the safety net on this side, run before anything is
// stored and again when a stored record is loaded.

static bool thresholdsValid(int bLow, int bHigh, int tLow, int tHigh) {
  return bLow  >= BOILER_THRESHOLD_MIN_C && bLow  <= BOILER_THRESHOLD_MAX_C &&
         bHigh >= BOILER_THRESHOLD_MIN_C && bHigh <= BOILER_THRESHOLD_MAX_C &&
         tLow  >= TANK_THRESHOLD_MIN_C   && tLow  <= TANK_THRESHOLD_MAX_C &&
         tHigh >= TANK_THRESHOLD_MIN_C   && tHigh <= TANK_THRESHOLD_MAX_C &&
         bHigh - bLow >= THRESHOLD_MIN_GAP_C &&
         tHigh - tLow >= THRESHOLD_MIN_GAP_C;
}

static uint32_t storedThresholdsChecksum(const StoredThresholds& t) {
  const uint8_t* b = (const uint8_t*)&t;
  uint32_t sum = 0;
  for (size_t i = 0; i < offsetof(StoredThresholds, checksum); i++) sum += b[i];
  return sum;
}

// Loads the stored thresholds into the variables in use.
// Returns true only if a valid record was found; otherwise the
// factory defaults (75/87, 50/100) stay in use. Never erases.
static bool loadStoredThresholds() {
  EEPROM.begin(512);
  StoredThresholds t;
  EEPROM.get(STORED_THRESHOLDS_OFFSET, t);
  EEPROM.end();
  if (t.magic != STORED_THRESHOLDS_MAGIC) return false;
  if (t.checksum != storedThresholdsChecksum(t)) return false;
  if (!thresholdsValid(t.boilerLow, t.boilerHigh, t.tankLow, t.tankHigh))
    return false;
  boilerLowC  = t.boilerLow;
  boilerHighC = t.boilerHigh;
  tankLowC    = t.tankLow;
  tankHighC   = t.tankHigh;
  return true;
}

// Stores new thresholds and puts them in use at once. Callers
// must have validated the values with thresholdsValid() first.
static void saveStoredThresholds(int bLow, int bHigh, int tLow, int tHigh) {
  StoredThresholds t;
  memset(&t, 0, sizeof(t));
  t.magic = STORED_THRESHOLDS_MAGIC;
  t.boilerLow  = (uint8_t)bLow;
  t.boilerHigh = (uint8_t)bHigh;
  t.tankLow    = (uint8_t)tLow;
  t.tankHigh   = (uint8_t)tHigh;
  t.checksum = storedThresholdsChecksum(t);
  EEPROM.begin(512);
  EEPROM.put(STORED_THRESHOLDS_OFFSET, t);
  EEPROM.commit();
  EEPROM.end();
  boilerLowC  = bLow;
  boilerHighC = bHigh;
  tankLowC    = tLow;
  tankHighC   = tHigh;
  Serial.printf("Thresholds saved: boiler %d/%d C, tank %d/%d C\n",
                bLow, bHigh, tLow, tHigh);
}

// Erases the stored thresholds (back to factory defaults).
// Called ONLY from the deliberate physical reset, together with
// the Wi-Fi credentials, the skip choice and the pairing.
static void eraseStoredThresholds() {
  EEPROM.begin(512);
  for (size_t i = 0; i < sizeof(StoredThresholds); i++)
    EEPROM.write(STORED_THRESHOLDS_OFFSET + i, 0);
  EEPROM.commit();
  EEPROM.end();
  boilerLowC  = BOILER_LOW_DEFAULT_C;
  boilerHighC = BOILER_HIGH_DEFAULT_C;
  tankLowC    = TANK_LOW_DEFAULT_C;
  tankHighC   = TANK_HIGH_DEFAULT_C;
}

// ---------------- Module count (emulated EEPROM) ----------------
// Same pattern as the other records: magic + value + checksum
// at its own offset (448). Only 1 and 2 are valid; anything
// else (blank EEPROM, corruption) leaves the default of 2
// modules in use, so an existing build never loses its tank
// reading by updating the firmware.

static uint32_t storedModuleCountChecksum(const StoredModuleCount& m) {
  const uint8_t* b = (const uint8_t*)&m;
  uint32_t sum = 0;
  for (size_t i = 0; i < offsetof(StoredModuleCount, checksum); i++) sum += b[i];
  return sum;
}

// Loads the stored module count. Returns true only if a valid
// record was found. Never erases anything.
static bool loadStoredModuleCount() {
  EEPROM.begin(512);
  StoredModuleCount m;
  EEPROM.get(STORED_MODULE_COUNT_OFFSET, m);
  EEPROM.end();
  if (m.magic != STORED_MODULE_COUNT_MAGIC) return false;
  if (m.checksum != storedModuleCountChecksum(m)) return false;
  if (m.moduleCount != 1 && m.moduleCount != 2) return false;
  moduleCount = m.moduleCount;
  return true;
}

// Stores the first-setup module count. The only callers are
// the setup-portal save/skip handlers, and only when no valid
// record exists yet; both restart immediately afterwards, so
// sensor initialisation at the next startup follows the
// locked choice. The normal station page has no caller here.
// Callers must have validated the value (1 or 2) first. The
// tank probe state is cleared for one module so no stale tank
// temperature or fault can leak into the web page, /json or
// the next ESP-NOW frame before the restart.
static void saveStoredModuleCount(int count) {
  StoredModuleCount m;
  memset(&m, 0, sizeof(m));
  m.magic = STORED_MODULE_COUNT_MAGIC;
  m.moduleCount = (uint8_t)count;
  m.checksum = storedModuleCountChecksum(m);
  EEPROM.begin(512);
  EEPROM.put(STORED_MODULE_COUNT_OFFSET, m);
  EEPROM.commit();
  EEPROM.end();
  moduleCount = count;
  moduleCountStored = true;
  if (!tankEnabled()) {
    lastTankTempC = NAN;
    lastTankOk = false;
    lastTankFault = 0;
  }
  Serial.printf("Module count saved: %d (%s)\n", count,
                tankEnabled() ? "boiler + tank" : "boiler only");
}

// Erases the stored module count (back to the two-module
// default). Called ONLY from the deliberate physical reset,
// together with the other stored records.
static void eraseStoredModuleCount() {
  EEPROM.begin(512);
  for (size_t i = 0; i < sizeof(StoredModuleCount); i++)
    EEPROM.write(STORED_MODULE_COUNT_OFFSET + i, 0);
  EEPROM.commit();
  EEPROM.end();
  moduleCount = MODULE_COUNT_DEFAULT;
  moduleCountStored = false;
}



// Parses a MAC address typed in plain text, as shown on the house
// box screen. Separators (colon, dash, dot, space) are optional,
// case does not matter: "A1:B2:C3:D4:E5:F6", "A1B2 C3D4 E5F6" and
// "a1b2c3d4e5f6" are all accepted. Exactly 12 hex digits required.
static bool parseMacText(const char* text, uint8_t mac[6]) {
  int digits = 0;
  uint8_t value = 0;
  for (const char* c = text; *c; c++) {
    int nibble;
    if (*c >= '0' && *c <= '9') nibble = *c - '0';
    else if (*c >= 'a' && *c <= 'f') nibble = *c - 'a' + 10;
    else if (*c >= 'A' && *c <= 'F') nibble = *c - 'A' + 10;
    else if (*c == ':' || *c == '-' || *c == '.' || *c == ' ') continue;
    else return false;
    value = (uint8_t)((value << 4) | nibble);
    digits++;
    if (digits % 2 == 0) {
      if (digits > 12) return false;
      mac[digits / 2 - 1] = value;
      value = 0;
    }
  }
  return digits == 12 && macLooksValid(mac);
}

static String macToText(const uint8_t mac[6]) {
  char buf[18];
  snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X",
           mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  return String(buf);
}

// Reads the physical reset pin once at startup. Internal pull-up:
// unconnected, the pin reads HIGH and nothing happens. The GND jumper
// must hold the pin low steadily for about half a second, so a brief
// glitch cannot trigger an erase.
static bool resetJumperPresent() {
  pinMode(RESET_PIN, INPUT_PULLUP);
  for (int i = 0; i < 25; i++) {
    if (digitalRead(RESET_PIN) != LOW) return false;
    delay(20);
  }
  return true;
}

static bool wifiConfigured() {
  return storedSsid[0] != '\0';
}

static void setRadioChannel(uint8_t ch) {
  if (ch < 1 || ch > 13) ch = FALLBACK_CHANNEL;
  wifi_promiscuous_enable(1);
  wifi_set_channel(ch);
  wifi_promiscuous_enable(0);
  currentChannel = ch;
}

// ESP-NOW roles: COMBO on both boxes and for the broadcast peer.
// Field test (December 14, 2026): with CONTROLLER/SLAVE roles the
// transmitter reported "send OK" every minute on channel 6, yet the
// receiver, restarted on channel 6, never received a single frame.
// COMBO is the role combination known to work reliably for
// broadcast ESP-NOW on the ESP8266.
// (Re)registers the ESP-NOW peer on the current channel. ESP-NOW and Wi-Fi
// share the same radio: when connected to the router, frames go out
// on the router channel, and the house box must listen on the same one.
static void refreshPeer(uint8_t ch) {
  if (peerAdded) esp_now_del_peer(peerMac());
  int peerRc = esp_now_add_peer(peerMac(), ESP_NOW_ROLE_COMBO, ch, NULL, 0);
  peerAdded = true;
  Serial.printf("ESP-NOW peer: %s %02X:%02X:%02X:%02X:%02X:%02X channel %u (rc=%d)\n",
                unicastConfigured() ? "unicast" : "broadcast",
                peerMac()[0], peerMac()[1], peerMac()[2],
                peerMac()[3], peerMac()[4], peerMac()[5], ch, peerRc);
}

static int32_t scanChannelForSsid(const char* ssid) {
  int n = WiFi.scanNetworks();
  int32_t found = -1;
  for (int i = 0; i < n; i++) {
    if (WiFi.SSID(i) == ssid) { found = WiFi.channel(i); break; }
  }
  WiFi.scanDelete();
  return found;
}

static void onDataSent(uint8_t* mac, uint8_t status) {
  (void)mac;
  bool acked = (status == 0);
  // Log state changes only: in fast-resend mode this callback
  // fires every 5 seconds and would flood the serial monitor.
  if (acked != lastSendAcked) {
    Serial.printf("[ESP-NOW] send %s (channel %u)%s\n",
                  acked ? "OK" : "no ack", currentChannel,
                  acked ? " - back to 1 frame/minute"
                        : " - fast resend every 5 seconds until ack");
    if (acked) fastResendCount = 0;
  }
  lastSendAcked = acked;
}

// Reads one probe. Valid range is generous on purpose: the tank
// can approach 100 C if the boiler overheats, so the upper bound
// must not reject a real overheat reading.
static float readProbe(Max31865Pt100& rtd, bool& ok, uint8_t& fault) {
  uint16_t raw = rtd.readRTD();
  fault = rtd.readFault();
  (void)raw;
  float t = rtd.temperature(RNOMINAL, RREF);
  if (fault) rtd.clearFault();
  ok = (fault == 0) && t > -20.0f && t < 180.0f;
  return t;
}

static void measureAndSend() {
  bool boilerOk;
  uint8_t boilerFault;
  float t = readProbe(rtdBoiler, boilerOk, boilerFault);
  // One-module mode (December 30, 2026): the tank module is
  // not fitted (or not wanted), so it is never read at all.
  // No tank temperature and, crucially, no tank sensor fault:
  // an absent module must not look like a broken probe.
  bool tankOk = false;
  uint8_t tankFault = 0;
  float tankT = NAN;
  if (tankEnabled()) tankT = readProbe(rtdTank, tankOk, tankFault);
  // Calibration offset (official value 0.0 C, see configuration
  // above): applied only to a valid boiler reading, before the
  // web page, /json, ESP-NOW and threshold checks all use it.
  if (boilerOk) t += BOILER_TEMP_OFFSET_C;

  lastTempC = t;
  lastSensorOk = boilerOk;
  lastFault = boilerFault;
  lastTankTempC = tankT;
  lastTankOk = tankOk;
  lastTankFault = tankFault;
  lastMeasureAt = millis();
  firstMeasureDone = true;

  Packet p;
  p.magic = PACKET_MAGIC;
  p.version = PACKET_VERSION;
  p.tempC = boilerOk ? t : NAN;
  p.sensorOk = boilerOk ? 1 : 0;
  p.fault = boilerFault;
  p.tankTempC = tankOk ? tankT : NAN;
  p.tankOk = tankOk ? 1 : 0;
  p.tankFault = tankFault;
  p.seq = ++seqCounter;
  p.channel = currentChannel;
  // Thresholds in use ride along in every frame (packet v3+), so
  // the house box alarms on exactly the values set here. The
  // tank thresholds are the stored values even in one-module
  // mode, where moduleCount == 1 tells the house box not to
  // apply them (packet v4, December 30, 2026).
  p.boilerLow  = (uint8_t)boilerLowC;
  p.boilerHigh = (uint8_t)boilerHighC;
  p.tankLow    = (uint8_t)tankLowC;
  p.tankHigh   = (uint8_t)tankHighC;
  p.moduleCount = (uint8_t)moduleCount;
  lastFastResendAt = millis();
  if (peerPaired) {
    lastPacket = p;
    haveLastPacket = true;
    esp_now_send(peerMac(), (uint8_t*)&p, sizeof(p));
  }
  // Unpaired: send nothing. The house box is still alternating its
  // MAC on its screen; a frame now would make it learn this box
  // and stop showing the MAC before it could be copied here.

  if (tankEnabled()) {
    Serial.printf("[measurement #%lu] boiler %.1f C ok=%d fault=0x%02X | tank %.1f C ok=%d fault=0x%02X  WiFi=%s  IP=%s\n",
                (unsigned long)p.seq, t, boilerOk ? 1 : 0, boilerFault,
                tankT, tankOk ? 1 : 0, tankFault,
                portalMode ? "portal" : espnowOnlyMode ? "disabled" :
                (WiFi.status() == WL_CONNECTED ? "connected" : "not connected"),
                WiFi.localIP().toString().c_str());
  } else {
    // One module: say so plainly, no tank value, no tank fault.
    Serial.printf("[measurement #%lu] boiler %.1f C ok=%d fault=0x%02X | tank disabled (1 module)  WiFi=%s  IP=%s\n",
                (unsigned long)p.seq, t, boilerOk ? 1 : 0, boilerFault,
                portalMode ? "portal" : espnowOnlyMode ? "disabled" :
                (WiFi.status() == WL_CONNECTED ? "connected" : "not connected"),
                WiFi.localIP().toString().c_str());
  }
  if (!peerPaired) {
    Serial.println("[pairing] house box MAC not entered yet: no ESP-NOW frame sent, setup portal open");
  }
}

static String stateText() {
  if (!firstMeasureDone) return TXT_PENDING;
  if (!lastSensorOk)     return TXT_FAULT;
  if (lastTempC < (float)boilerLowC)  return TXT_LOW;
  if (lastTempC > (float)boilerHighC) return TXT_HIGH;
  return TXT_NORMAL;
}

// Temperature page with a small inline SVG scene, no external
// resource: the page is fully self-contained so the ESP8266 can
// serve it alone. Four visual states, driven in the browser by
// polling /json every 10 s (no full page reload):
//   normal (between thresholds) : animated flame in the firebox
//   low    (below min) : flame out, glowing embers, cold
//                       character in hat and coat, icicle on nose
//   high   (above max) : huge flame and a fire truck appears
//   fault / pending   : grey boiler with a big question mark
// The scene markup lives in flash (PROGMEM); only the small
// header/footer with the localized labels is built per request.
// Every visible text follows LANGUAGE_FR / LANGUAGE_EN (checked
// December 15, 2026 at BL08FR's request): page title, "Chaudiere"/
// "Boiler" heading above the boiler SVG, "Ballon d'eau chaude"/
// "Hot water tank" label above the tank SVG, state, thresholds,
// measurement, channel, and both SVG aria-labels. The scene itself
// contains no visible hard-coded text (only "--", "?" and numbers).
static const char PAGE_SCENE[] PROGMEM = R"HTML(
<style>
body{font-family:sans-serif;text-align:center;margin:1em;color:#222}
#temp{font-size:4em;font-weight:bold;margin:.1em}
svg{max-width:640px;width:100%;height:auto}
.flame{transform-origin:320px 295px;animation:flick .45s ease-in-out infinite alternate}
.flame2{animation-duration:.32s}
@keyframes flick{from{transform:scaleY(.92) skewX(-2deg)}to{transform:scaleY(1.08) skewX(2deg)}}
.ember{animation:glow 1.6s ease-in-out infinite alternate}
@keyframes glow{from{opacity:.45}to{opacity:1}}
.shiver{animation:shiv .18s linear infinite alternate}
@keyframes shiv{from{transform:translateX(-1.5px)}to{transform:translateX(1.5px)}}
.beacon{animation:flash .5s steps(2) infinite}
@keyframes flash{from{opacity:.15}to{opacity:1}}
.smoke{animation:rise 2.4s linear infinite;opacity:0}
@keyframes rise{0%{transform:translateY(0);opacity:.55}100%{transform:translateY(-46px);opacity:0}}
</style>
<div id="temp">--</div>
<svg id="boilerSvg" viewBox="0 0 640 360" role="img">
  <!-- boiler centred on x=320, aligned with the tank below; the
       cold character and fire truck stay on the right -->
  <g transform="translate(70,0)">
  <!-- chimney and smoke -->
  <rect x="292" y="38" width="34" height="78" fill="#777"/>
  <g id="smoke" fill="#bbb">
    <circle class="smoke" cx="309" cy="34" r="11"/>
    <circle class="smoke" cx="309" cy="34" r="8" style="animation-delay:.8s"/>
    <circle class="smoke" cx="309" cy="34" r="6" style="animation-delay:1.6s"/>
  </g>
  <!-- boiler body -->
  <rect id="boilerBody" x="150" y="110" width="200" height="220" rx="18" fill="#b03a2e"/>
  <rect x="150" y="110" width="200" height="34" rx="16" fill="#922b21"/>
  <circle cx="250" cy="160" r="17" fill="#f9e79f" stroke="#555" stroke-width="3"/>
  <line x1="250" y1="160" x2="260" y2="150" stroke="#c0392b" stroke-width="3"/>
  <!-- firebox door -->
  <rect x="185" y="192" width="130" height="112" rx="12" fill="#2b2b2b"/>
  <rect x="185" y="192" width="130" height="112" rx="12" fill="none" stroke="#555" stroke-width="5"/>
  <!-- logs -->
  <g stroke="#6e2c00" stroke-width="11" stroke-linecap="round">
    <line x1="205" y1="292" x2="292" y2="292"/>
    <line x1="215" y1="280" x2="285" y2="284"/>
  </g>
  <!-- glowing embers (low state) -->
  <g id="embers" fill="#e67e22" style="display:none">
    <circle class="ember" cx="222" cy="288" r="8"/>
    <circle class="ember" cx="248" cy="294" r="10" fill="#e74c3c" style="animation-delay:.4s"/>
    <circle class="ember" cx="274" cy="288" r="8" style="animation-delay:.8s"/>
    <circle class="ember" cx="236" cy="280" r="6" fill="#f39c12" style="animation-delay:1.1s"/>
    <circle class="ember" cx="262" cy="281" r="6" style="animation-delay:.2s"/>
  </g>
  <!-- normal flame -->
  <g id="flameNormal">
    <path class="flame" d="M250 296 C222 262 228 232 250 202 C272 232 278 262 250 296Z" fill="#e67e22"/>
    <path class="flame flame2" d="M250 296 C234 272 238 250 250 228 C262 250 266 272 250 296Z" fill="#f1c40f"/>
  </g>
  <!-- huge flame (high state), bursting out of the firebox -->
  <g id="flameHuge" style="display:none">
    <path class="flame" d="M250 300 C196 240 205 160 250 96 C295 160 304 240 250 300Z" fill="#d35400" opacity=".92"/>
    <path class="flame flame2" d="M250 300 C214 248 220 190 250 140 C280 190 286 248 250 300Z" fill="#e67e22"/>
    <path class="flame" d="M250 300 C232 264 236 226 250 192 C264 226 268 264 250 300Z" fill="#f9e79f"/>
  </g>
  <!-- fault / pending: big question mark -->
  <g id="faultMark" style="display:none">
    <text x="250" y="285" font-size="96" font-weight="bold" fill="#ecf0f1" text-anchor="middle">?</text>
  </g>
  </g>
  <!-- cold character (low state): hat, coat, scarf, icicle on nose -->
  <g id="coldPerson" class="shiver" style="display:none">
    <path d="M452 330 L466 238 L506 238 L520 330Z" fill="#2471a3"/>
    <rect x="462" y="262" width="48" height="10" fill="#1a5276"/>
    <circle cx="486" cy="208" r="27" fill="#f5cba7"/>
    <path d="M456 198 A30 30 0 0 1 516 198Z" fill="#c0392b"/>
    <rect x="452" y="194" width="68" height="11" rx="5" fill="#922b21"/>
    <circle cx="486" cy="168" r="9" fill="#ecf0f1"/>
    <rect x="464" y="228" width="44" height="13" rx="6" fill="#f39c12"/>
    <circle cx="477" cy="207" r="3" fill="#222"/>
    <circle cx="497" cy="207" r="3" fill="#222"/>
    <path d="M474 224 Q486 217 498 224" stroke="#7e5109" stroke-width="3" fill="none"/>
    <path d="M486 210 L481 232 L491 232Z" fill="#aed6f1"/>
    <path d="M486 232 L483 248 L489 248Z" fill="#d6eaf8"/>
    <line x1="466" y1="252" x2="440" y2="292" stroke="#2471a3" stroke-width="13" stroke-linecap="round"/>
    <line x1="506" y1="252" x2="532" y2="292" stroke="#2471a3" stroke-width="13" stroke-linecap="round"/>
  </g>
  <!-- fire truck (high state) -->
  <g id="fireTruck" style="display:none">
    <rect x="392" y="248" width="150" height="56" rx="8" fill="#c0392b"/>
    <path d="M542 304 L542 258 L576 258 L604 284 L604 304Z" fill="#e74c3c"/>
    <rect x="550" y="264" width="24" height="18" fill="#aed6f1"/>
    <rect x="404" y="258" width="70" height="34" fill="#ecf0f1"/>
    <g stroke="#f39c12" stroke-width="5">
      <line x1="398" y1="240" x2="548" y2="240"/>
      <line x1="410" y1="240" x2="410" y2="230"/><line x1="440" y1="240" x2="440" y2="230"/>
      <line x1="470" y1="240" x2="470" y2="230"/><line x1="500" y1="240" x2="500" y2="230"/>
      <line x1="530" y1="240" x2="530" y2="230"/>
    </g>
    <circle class="beacon" cx="560" cy="250" r="8" fill="#f1c40f"/>
    <circle cx="428" cy="308" r="17" fill="#222"/><circle cx="428" cy="308" r="7" fill="#bbb"/>
    <circle cx="516" cy="308" r="17" fill="#222"/><circle cx="516" cy="308" r="7" fill="#bbb"/>
    <circle cx="578" cy="308" r="17" fill="#222"/><circle cx="578" cy="308" r="7" fill="#bbb"/>
  </g>
  <line x1="60" y1="332" x2="620" y2="332" stroke="#999" stroke-width="3"/>
</svg>

<div id="tank" style="font-size:1.6em;font-weight:bold;margin-top:.4em"></div>
<svg id="tankSvg" viewBox="0 0 640 300" role="img">
  <!-- hot-water tank: vertical cylinder under the boiler scene,
       temperature written big on the tank itself. Water colour
       follows the tank thresholds: pale blue below the tank minimum, teal
       in the normal range, red above the maximum, grey on fault. -->
  <rect x="300" y="18" width="18" height="42" fill="#7f8c8d"/>
  <rect x="322" y="18" width="18" height="42" fill="#95a5a6"/>
  <rect id="tankBody" x="235" y="55" width="170" height="205" rx="42" fill="#148f77"/>
  <rect x="235" y="55" width="170" height="34" rx="17" fill="#000" opacity=".14"/>
  <rect x="252" y="78" width="20" height="155" rx="10" fill="#fff" opacity=".28"/>
  <circle cx="320" cy="112" r="17" fill="#f9e79f" stroke="#555" stroke-width="3"/>
  <line x1="320" y1="112" x2="330" y2="102" stroke="#c0392b" stroke-width="3"/>
  <text id="tankTempSvg" x="320" y="190" font-size="44" font-weight="bold" fill="#fff" text-anchor="middle">--</text>
  <text id="tankMark" x="320" y="238" font-size="34" font-weight="bold" fill="#fff" text-anchor="middle" style="display:none">?</text>
  <g id="tankSteam" fill="#bbb" style="display:none">
    <circle class="smoke" cx="309" cy="14" r="9"/>
    <circle class="smoke" cx="330" cy="14" r="7" style="animation-delay:.8s"/>
  </g>
  <g id="tankSnow" stroke="#aed6f1" stroke-width="4" stroke-linecap="round" style="display:none">
    <line x1="205" y1="105" x2="225" y2="125"/><line x1="225" y1="105" x2="205" y2="125"/>
    <line x1="215" y1="100" x2="215" y2="130"/>
    <line x1="415" y1="105" x2="435" y2="125"/><line x1="435" y1="105" x2="415" y2="125"/>
    <line x1="425" y1="100" x2="425" y2="130"/>
  </g>
  <line x1="255" y1="260" x2="245" y2="282" stroke="#555" stroke-width="9" stroke-linecap="round"/>
  <line x1="385" y1="260" x2="395" y2="282" stroke="#555" stroke-width="9" stroke-linecap="round"/>
  <line x1="60" y1="284" x2="620" y2="284" stroke="#999" stroke-width="3"/>
</svg>
)HTML";

// Display-only conversion of a threshold for labels; the stored
// and transmitted values always stay in whole degrees Celsius.
static int displayThreshold(int tempC) {
#if TEMP_UNIT_F
  return (int)lroundf(tempC * 9.0f / 5.0f + 32.0f);
#else
  return tempC;
#endif
}

// The one-or-two modules choice (December 30, 2026), setup
// portal ONLY (locked after first setup, December 31, 2026).
// The portal caller wraps it in its form, before
// thresholdsFieldsHtml(true) so the script there can show or
// hide the tank threshold menus to match. The normal station
// page must never call this. A plain <select>: 1 or 2.
static String moduleCountFieldsHtml() {
  String html = "<fieldset><legend>" TXT_MODULE_TITLE "</legend>"
    "<p><label><select id='module_count' name='module_count'>"
    "<option value='1'";
  if (moduleCount == 1) html += " selected";
  html += ">" TXT_MODULE_ONE "</option><option value='2'";
  if (moduleCount == 2) html += " selected";
  html += ">" TXT_MODULE_TWO "</option></select></label></p>"
    "<p><small>" TXT_MODULE_HINT "</small></p></fieldset>";
  return html;
}

// Reads the module-count field of a submitted form. Only 1
// and 2 are accepted; anything else is rejected before
// anything is stored.
static bool parseModuleCountForm(int& count) {
  if (!server.hasArg("module_count")) return false;
  count = server.arg("module_count").toInt();
  return count == 1 || count == 2;
}

// The threshold drop-down menus, shared by the normal web page
// and the setup portal (the caller wraps them in its own
// <form>). moduleChoiceEditable is true only in the portal
// while no module-count record is stored: then the tank menus
// follow the selector live. In station mode, and in a portal
// reopened after the choice was locked, there is no selector
// and the tank menus follow the locked mode instead.
// Options are generated in JavaScript, one per degree over each
// menu range, labelled in the selected display unit while the
// submitted values stay in degrees Celsius. The 5 C minimum gap
// between min and max cannot be violated and needs no error
// message (BL08FR's interface rule, December 16, 2026): raising
// the minimum to less than 5 C under the maximum pushes the
// maximum up to 5 C above it; lowering the maximum to less
// than 5 C over the minimum pulls the minimum down to 5 C
// under it; at the range ends the moved value simply stops
// (boiler maximum 110 C, so minimum at most 105 C, and the
// minimum is pulled back to 105 if 106-110 is picked).
static String thresholdsFieldsHtml(bool moduleChoiceEditable) {
  // Tank menus exist in the first-setup portal (shown/hidden
  // live by the module selector) and whenever two-module mode
  // is locked. In locked one-module mode they are omitted
  // entirely: no tank threshold is shown, submitted or
  // applied, and parseThresholdsForm() keeps the stored
  // values untouched.
  const bool showTankFields = moduleChoiceEditable || tankEnabled();
  String html = "<fieldset><legend>" TXT_THR_TITLE "</legend>"
    "<p><label>" TXT_THR_BOILER_MIN "<br>"
    "<select id='thr_b_low' name='boiler_low'></select></label> "
    "<label>" TXT_THR_BOILER_MAX "<br>"
    "<select id='thr_b_high' name='boiler_high'></select></label></p>";
  if (showTankFields) {
    html += "<div id='thr_tank_fields'>"
      "<p><label>" TXT_THR_TANK_MIN "<br>"
      "<select id='thr_t_low' name='tank_low'></select></label> "
      "<label>" TXT_THR_TANK_MAX "<br>"
      "<select id='thr_t_high' name='tank_high'></select></label></p>"
      "</div>";
  }
  html += "<p><small>" TXT_THR_HINT "</small></p></fieldset>"
    "<script>"
    "var THR_UF=" TXT_UF_JS ";"
    "function thrLabel(v){return (THR_UF?Math.round(v*9/5+32):v)+' " TXT_UNIT_JS "';}"
    "function thrBuild(id,lo,hi,val){var s=document.getElementById(id);"
    "for(var v=lo;v<=hi;v++){var o=document.createElement('option');"
    "o.value=v;o.text=thrLabel(v);s.add(o);}s.value=val;}"
    "function thrPair(lowId,highId,lo,hi){"
    "var low=document.getElementById(lowId),high=document.getElementById(highId);"
    "low.onchange=function(){var l=+low.value,h=+high.value;"
    "if(h<l+5){h=Math.min(hi,l+5);high.value=h;}"
    "if(h<l+5){low.value=h-5;}};"
    "high.onchange=function(){var l=+low.value,h=+high.value;"
    "if(l>h-5){l=Math.max(lo,h-5);low.value=l;}"
    "if(l>h-5){high.value=l+5;}};}"
    "thrBuild('thr_b_low'," + String(BOILER_THRESHOLD_MIN_C) + "," +
      String(BOILER_THRESHOLD_MAX_C) + "," + String(boilerLowC) + ");"
    "thrBuild('thr_b_high'," + String(BOILER_THRESHOLD_MIN_C) + "," +
      String(BOILER_THRESHOLD_MAX_C) + "," + String(boilerHighC) + ");"
    "thrPair('thr_b_low','thr_b_high'," + String(BOILER_THRESHOLD_MIN_C) +
      "," + String(BOILER_THRESHOLD_MAX_C) + ");";
  if (showTankFields) {
    html +=
      "thrBuild('thr_t_low'," + String(TANK_THRESHOLD_MIN_C) + "," +
        String(TANK_THRESHOLD_MAX_C) + "," + String(tankLowC) + ");"
      "thrBuild('thr_t_high'," + String(TANK_THRESHOLD_MIN_C) + "," +
        String(TANK_THRESHOLD_MAX_C) + "," + String(tankHighC) + ");"
      "thrPair('thr_t_low','thr_t_high'," + String(TANK_THRESHOLD_MIN_C) +
        "," + String(TANK_THRESHOLD_MAX_C) + ");";
  }
  if (moduleChoiceEditable) {
    // First-setup portal only: show the tank menus only when
    // two modules are selected, following the selector live,
    // before anything is saved. Station mode emits no such
    // script and has no module_count element to follow.
    html +=
      "var mc=document.getElementById('module_count');"
      "function thrModuleToggle(){"
      "document.getElementById('thr_tank_fields').style.display="
      "(mc&&mc.value==='1')?'none':'';}"
      "if(mc){mc.onchange=thrModuleToggle;thrModuleToggle();}";
  }
  html += "</script>";
  return html;
}

// Reads the four threshold fields of a submitted form and
// checks them (ranges and 5 C gap) before anything is stored.
// The menus already enforce this; this is the invisible safety
// net for a hand-crafted or corrupted submission.
static bool parseThresholdsForm(int& bLow, int& bHigh, int& tLow, int& tHigh,
                                bool tankFieldsOptional) {
  if (!server.hasArg("boiler_low") || !server.hasArg("boiler_high"))
    return false;
  bLow  = server.arg("boiler_low").toInt();
  bHigh = server.arg("boiler_high").toInt();
  if (tankFieldsOptional) {
    // Locked one-module mode (or first setup choosing one
    // module): keep the stored tank thresholds untouched and
    // unapplied, and ignore any tank fields a stale or
    // hand-crafted submission might still carry. The caller
    // decides this from the locked/selected mode, never from
    // a module_count field submitted to the station page.
    tLow  = tankLowC;
    tHigh = tankHighC;
  } else if (server.hasArg("tank_low") && server.hasArg("tank_high")) {
    tLow  = server.arg("tank_low").toInt();
    tHigh = server.arg("tank_high").toInt();
  } else {
    return false;
  }
  return thresholdsValid(bLow, bHigh, tLow, tHigh);
}

static void handleRoot() {
  String html = "<!doctype html><html lang='" TXT_LANG "'><head><meta charset='utf-8'>"
                "<meta name='viewport' content='width=device-width,initial-scale=1'>"
                "<title>" TXT_TITLE "</title></head><body>"
                "<h1>" TXT_TITLE "</h1>"
                "<h2>" TXT_BOILER "</h2>";
  html += FPSTR(PAGE_SCENE);
  if (!tankEnabled()) {
    // One-module mode: hide the tank line and scene from the
    // first paint (the /json script below keeps them hidden).
    // No tank temperature, no tank fault text, ever.
    html += "<style>#tank,#tankSvg{display:none}</style>";
  }
  html += "<p>" TXT_STATE ": <b id='state'>" + stateText() + "</b> ("
          TXT_THRESHOLDS " " + String(displayThreshold(boilerLowC)) + " / " +
          String(displayThreshold(boilerHighC)) + " " TXT_UNIT;
  if (tankEnabled()) {
    html += ", " TXT_TANK " " +
            String(displayThreshold(tankLowC)) + " / " +
            String(displayThreshold(tankHighC)) + " " TXT_UNIT;
  }
  html += ")</p>";
  // Adjustable thresholds only (December 16, 2026), saved to
  // EEPROM on this box and sent to the house box in the next
  // frame (immediately, see handleThresholdsSave). The module
  // count is deliberately absent here: chosen once in the
  // setup access-point portal, then locked like the SSID
  // (December 31, 2026). Temperatures and thresholds above
  // already reflect the locked one- or two-module mode.
  html += "<form method='POST' action='/thresholds'>";
  html += thresholdsFieldsHtml(false);
  html += "<p><button type='submit'>" TXT_THR_SAVE "</button></p></form>";
  html += "<p>Wi-Fi (" + String(WiFi.RSSI()) + " dBm)</p>";
  html += "<p>" TXT_MEASURE "<span id='seq'>" + String(seqCounter) + "</span>"
          " - " TXT_CHANNEL " " + String(currentChannel) +
          " - MAC " + WiFi.macAddress() +
          " - house box " + (peerPaired ? macToText(PEER_MAC) : String("not paired")) + "</p>";
  // Poll /json every 10 s and switch the scene, no page reload.
  html += "<script>"
          "var L={low:'" TXT_LOW "',high:'" TXT_HIGH "',normal:'" TXT_NORMAL
          "',fault:'" TXT_FAULT "',pending:'" TXT_PENDING "'};"
          "function show(id,on){document.getElementById(id).style.display=on?'':'none';}"
          "var UF=" TXT_UF_JS ";"
          "function cv(t){return UF?t*9/5+32:t;}"
          "function upd(d){"
          "var t=d.tempC,ok=d.sensorOk&&t!==null;"
          "document.getElementById('seq').textContent=d.seq;"
          // One-module mode: tank line and scene stay hidden,
          // no tank fault is ever computed or shown.
          "var ten=d.tankEnabled!==false;"
          "show('tank',ten);show('tankSvg',ten);"
          "if(ten){"
          "var tt=d.tankTempC,tok=d.tankOk&&tt!==null;"
          "var tst=!tok?'fault':(tt<d.tankLow?'low':(tt>d.tankHigh?'high':'normal'));"
          "document.getElementById('tank').innerHTML=\"" TXT_TANK " : \"+(tok?cv(tt).toFixed(1)+' " TXT_UNIT "':'" TXT_TANK_FAULT "');"
          "document.getElementById('tankTempSvg').textContent=tok?cv(tt).toFixed(1)+' " TXT_UNIT_JS "':'--';"
          "document.getElementById('tankBody').setAttribute('fill',tst==='fault'?'#808b96':(tst==='low'?'#5dade2':(tst==='high'?'#c0392b':'#148f77')));"
          "show('tankMark',tst==='fault');show('tankSteam',tst==='high');show('tankSnow',tst==='low');}"
          "var st=!ok?(d.seq>0?'fault':'pending'):(t<d.boilerLow?'low':(t>d.boilerHigh?'high':'normal'));"
          "document.getElementById('temp').innerHTML=ok?cv(t).toFixed(1)+' " TXT_UNIT "':'-- " TXT_UNIT "';"
          "document.getElementById('state').textContent=L[st];"
          "show('flameNormal',st==='normal');"
          "show('flameHuge',st==='high');"
          "show('fireTruck',st==='high');"
          "show('embers',st==='low');"
          "show('coldPerson',st==='low');"
          "show('faultMark',st==='fault'||st==='pending');"
          "show('smoke',st==='normal'||st==='high');"
          "document.getElementById('boilerBody').setAttribute('fill',"
          "(st==='fault'||st==='pending')?'#808b96':'#b03a2e');}"
          "function poll(){fetch('/json').then(function(r){return r.json();})"
          ".then(upd).catch(function(){});}"
          "document.getElementById('boilerSvg').setAttribute('aria-label',\"" TXT_BOILER "\");"
          "document.getElementById('tankSvg').setAttribute('aria-label',\"" TXT_TANK "\");"
          "poll();setInterval(poll,10000);"
          "</script></body></html>";
  server.send(200, "text/html; charset=utf-8", html);
}

static void handleJson() {
  String j = "{\"tempC\":";
  j += (firstMeasureDone && lastSensorOk) ? String(lastTempC, 2) : "null";
  j += ",\"sensorOk\":" + String(lastSensorOk ? "true" : "false");
  j += ",\"fault\":" + String(lastFault);
  // Module count (December 30, 2026): explicit, so consumers
  // never have to guess. In one-module mode tankTempC is
  // null, tankOk false and tankFault 0: no tank reading and
  // no tank sensor fault, tankEnabled says why.
  j += ",\"moduleCount\":" + String(moduleCount);
  j += ",\"tankEnabled\":" + String(tankEnabled() ? "true" : "false");
  j += ",\"tankTempC\":";
  j += (tankEnabled() && firstMeasureDone && lastTankOk)
           ? String(lastTankTempC, 2) : "null";
  j += ",\"tankOk\":" + String(tankEnabled() && lastTankOk ? "true" : "false");
  j += ",\"tankFault\":" + String(tankEnabled() ? lastTankFault : 0);
  j += ",\"seq\":" + String(seqCounter);
  j += ",\"channel\":" + String(currentChannel);
  // Thresholds in use, degrees C, so the page scene follows the
  // adjusted values instead of the old hard-coded 75/87, 50/100.
  // Tank thresholds are the stored values; with
  // tankEnabled false they are not applied anywhere.
  j += ",\"boilerLow\":" + String(boilerLowC);
  j += ",\"boilerHigh\":" + String(boilerHighC);
  j += ",\"tankLow\":" + String(tankLowC);
  j += ",\"tankHigh\":" + String(tankHighC);
  j += ",\"wifiRssi\":" + String(WiFi.RSSI()) + "}";
  server.send(200, "application/json", j);
}

// Normal station web page form (thresholds ONLY): validate,
// store in EEPROM, then push the new values to the house box
// at once with a fresh measurement. This endpoint cannot
// change the module count: a module_count field, if a stale
// cached page or a hand-crafted request still sends one, is
// ignored and never stored. The locked choice only changes
// through the physical factory reset and a new setup portal.
static void handleThresholdsSave() {
  int bLow, bHigh, tLow, tHigh;
  if (!parseThresholdsForm(bLow, bHigh, tLow, tHigh, !tankEnabled())) {
    server.send(400, "text/html; charset=utf-8",
                String("<!doctype html><html lang='") + TXT_LANG +
                "'><head><meta charset='utf-8'><title>" TXT_TITLE
                "</title></head><body><p>" TXT_CFG_BAD_THRESHOLDS
                "</p></body></html>");
    return;
  }
  saveStoredThresholds(bLow, bHigh, tLow, tHigh);
  // Fresh measurement at once: the house box gets the new
  // thresholds immediately, in the already locked module
  // mode. Sends nothing while unpaired.
  measureAndSend();
  server.sendHeader("Location", "/");
  server.send(303, "text/plain", "");
}

// Minimal HTML escaping for SSIDs shown in the portal form.
static String htmlEscape(const String& in) {
  String out;
  for (size_t i = 0; i < in.length(); i++) {
    char c = in[i];
    if (c == '&') out += "&amp;";
    else if (c == '<') out += "&lt;";
    else if (c == '>') out += "&gt;";
    else if (c == '"') out += "&quot;";
    else out += c;
  }
  return out;
}

// Setup portal page: scanned networks + password field. Served only
// in portal mode, on the box's own access point (192.168.4.1).
static void handlePortalRoot() {
  int n = WiFi.scanNetworks();
  String html = "<!doctype html><html lang='" TXT_LANG "'><head><meta charset='utf-8'>"
                "<meta name='viewport' content='width=device-width,initial-scale=1'>"
                "<title>" TXT_CFG_TITLE "</title></head><body>"
                "<h1>" TXT_CFG_TITLE "</h1><p>" TXT_CFG_INTRO "</p>"
                "<form method='POST' action='/save'>"
                "<p><label>" TXT_CFG_NETWORK "<br><select name='ssid'>";
  for (int i = 0; i < n; i++) {
    String ssid = WiFi.SSID(i);
    if (ssid.length() == 0) continue;
    html += "<option value=\"" + htmlEscape(ssid) + "\">" + htmlEscape(ssid) +
            " (" + String(WiFi.RSSI(i)) + " dBm)</option>";
  }
  WiFi.scanDelete();
  html += "</select></label></p>"
          "<p><label>" TXT_CFG_MANUAL "<br>"
          "<input name='ssid_manual' maxlength='32' value=\"" + htmlEscape(String(storedSsid)) + "\"></label></p>"
          "<p><label>" + String(storedSsid[0] ? TXT_CFG_PASS_KEEP : TXT_CFG_PASS) + "<br>"
          "<input name='password' type='password' maxlength='64'></label></p>"
          "<p><label>" TXT_CFG_MAC "<br>"
          "<input name='peer_mac' maxlength='23' placeholder='AA:BB:CC:DD:EE:FF' value=\"" +
          (peerPaired ? macToText(PEER_MAC) : String("")) + "\"></label><br>"
          "<small>" TXT_CFG_MAC_HINT "</small></p>";
  // Module-count choice ONLY while no valid record is stored
  // (first setup, or conservative migration of an older box
  // that reaches this portal before any choice was recorded):
  // same form as SSID/password, stored by either button below,
  // then locked. If the portal is reopened later (for example
  // to pair the house box) with a choice already stored, the
  // selector is not shown again and cannot be changed here;
  // only the physical factory reset reopens the choice.
  // Threshold menus stay available in the portal either way.
  if (!moduleCountStored) html += moduleCountFieldsHtml();
  html += thresholdsFieldsHtml(!moduleCountStored);
  html +=
          // One single MAC field above, shared by both choices below:
          // the house box pairing is the same whether this box joins
          // the home Wi-Fi or runs ESP-NOW only. Each button posts
          // the whole form to its own handler (formaction).
          "<p><button type='submit' formaction='/save'>" TXT_CFG_SAVE "</button></p>"
          "<p><button type='submit' formaction='/skip'>" TXT_CFG_SKIP "</button></p>"
          "</form>"
          "<p><small>" TXT_CFG_OWN_MAC + WiFi.macAddress() + "</small></p>"
          "</body></html>";
  server.send(200, "text/html; charset=utf-8", html);
}

// Resolves the house-box MAC from a portal field: empty keeps the
// already paired MAC, otherwise the plain-text value must parse
// and must not be this box own MAC (a copy mistake).
static bool resolvePortalPeerMac(const char* field, uint8_t mac[6]) {
  String text = server.arg(field);
  text.trim();
  if (text.length() == 0) {
    if (!peerPaired) return false;
    memcpy(mac, PEER_MAC, 6);
    return true;
  }
  if (!parseMacText(text.c_str(), mac)) return false;
  uint8_t own[6];
  WiFi.macAddress(own);
  return memcmp(mac, own, 6) != 0;
}

static void sendPortalError(const char* message) {
  server.send(400, "text/html; charset=utf-8",
              String("<!doctype html><html lang='") + TXT_LANG +
              "'><head><meta charset='utf-8'><title>" TXT_CFG_TITLE
              "</title></head><body><p>" + message + "</p></body></html>");
}

static void handlePortalSave() {
  String ssid = server.arg("ssid_manual");
  ssid.trim();
  if (ssid.length() == 0) ssid = server.arg("ssid");
  String password = server.arg("password");
  // Empty password with the already stored network keeps the stored
  // password: reopening the portal only to pair the house box must
  // not force retyping the Wi-Fi password.
  if (password.length() == 0 && ssid == storedSsid && storedPassword[0] != '\0') {
    password = storedPassword;
  }
  if (ssid.length() == 0 || ssid.length() > 32 || password.length() > 64) {
    sendPortalError(TXT_CFG_BAD);
    return;
  }
  uint8_t peerMacValue[6];
  if (!resolvePortalPeerMac("peer_mac", peerMacValue)) {
    sendPortalError(TXT_CFG_BAD_MAC);
    return;
  }
  int count = moduleCount;
  if (!moduleCountStored && !parseModuleCountForm(count)) {
    sendPortalError(TXT_CFG_BAD_MODULE_COUNT);
    return;
  }
  int bLow, bHigh, tLow, tHigh;
  if (!parseThresholdsForm(bLow, bHigh, tLow, tHigh, count == 1)) {
    sendPortalError(TXT_CFG_BAD_THRESHOLDS);
    return;
  }
  if (!moduleCountStored) saveStoredModuleCount(count);
  saveStoredThresholds(bLow, bHigh, tLow, tHigh);
  saveStoredWifi(ssid.c_str(), password.c_str());
  saveStoredPeer(peerMacValue);
  eraseSkipWifi();  // choosing a network cancels any previous skip choice
  Serial.printf("House box paired: %s\n", macToText(peerMacValue).c_str());
  Serial.printf("Wi-Fi credentials saved for SSID \"%s\", restarting\n", ssid.c_str());
  server.send(200, "text/html; charset=utf-8",
              "<!doctype html><html lang='" TXT_LANG "'><head><meta charset='utf-8'>"
              "<title>" TXT_CFG_TITLE "</title></head><body><p>" TXT_CFG_SAVED
              "</p></body></html>");
  // Restart shortly after the reply has been sent, as a Wi-Fi client.
  restartPending = true;
  restartAt = millis() + 1500UL;
}


// "Skip Wi-Fi setup": store the ESP-NOW-only choice persistently and
// restart. The portal will not reopen at the next starts; only the
// physical reset jumper brings the configuration back.
static void handlePortalSkip() {
  uint8_t peerMacValue[6];
  if (!resolvePortalPeerMac("peer_mac", peerMacValue)) {
    sendPortalError(TXT_CFG_BAD_MAC);
    return;
  }
  int count = moduleCount;
  if (!moduleCountStored && !parseModuleCountForm(count)) {
    sendPortalError(TXT_CFG_BAD_MODULE_COUNT);
    return;
  }
  int bLow, bHigh, tLow, tHigh;
  if (!parseThresholdsForm(bLow, bHigh, tLow, tHigh, count == 1)) {
    sendPortalError(TXT_CFG_BAD_THRESHOLDS);
    return;
  }
  if (!moduleCountStored) saveStoredModuleCount(count);
  saveStoredThresholds(bLow, bHigh, tLow, tHigh);
  eraseStoredWifi();
  saveSkipWifi();
  saveStoredPeer(peerMacValue);
  Serial.printf("House box paired: %s\n", macToText(peerMacValue).c_str());
  Serial.println("Wi-Fi setup skipped by user: ESP-NOW only, restarting");
  server.send(200, "text/html; charset=utf-8",
              "<!doctype html><html lang='" TXT_LANG "'><head><meta charset='utf-8'>"
              "<title>" TXT_CFG_TITLE "</title></head><body><p>" TXT_CFG_SKIPPED
              "</p></body></html>");
  restartPending = true;
  restartAt = millis() + 1500UL;
}


void setup() {
  Serial.begin(115200);
  // Wait for the USB-serial enumeration: with a shorter delay the
  // first startup lines (including the station MAC) are lost when
  // the board is plugged in with the serial monitor already open.
  delay(1000);
  Serial.println("\nBoiler box - starting");
  Serial.print("Station MAC: "); Serial.println(WiFi.macAddress());

  WiFi.persistent(false);  // credentials live in our EEPROM record, not the SDK's

  // Deliberate physical reset ONLY: GND jumper on RESET_PIN at power-up.
  // Connection failures never reach this code path and never erase
  // the stored credentials.
  if (resetJumperPresent()) {
    eraseStoredWifi();
    eraseSkipWifi();
    eraseStoredPeer();
    eraseStoredThresholds();
    eraseStoredModuleCount();
    Serial.println("Reset jumper detected: stored Wi-Fi credentials, skip choice, pairing, thresholds and module count erased");
  }

  bool haveStored = loadStoredWifi();
  loadStoredPeer();
  loadStoredThresholds();  // defaults stay if no valid record
  moduleCountStored = loadStoredModuleCount();
  // No valid record: historical default 2 modules. If this
  // box is already configured and paired it goes straight to
  // station mode with that default locked; the selector is
  // only ever offered if the setup portal opens before a
  // choice has been recorded.
  Serial.printf("Modules in use: %d (%s, %s)\n", moduleCount,
                tankEnabled() ? "boiler + tank" : "boiler only",
                moduleCountStored ? "locked stored choice"
                                  : "no stored choice yet");
  if (tankEnabled()) {
    Serial.printf("Thresholds in use: boiler %d/%d C, tank %d/%d C\n",
                  boilerLowC, boilerHighC, tankLowC, tankHighC);
  } else {
    Serial.printf("Thresholds in use: boiler %d/%d C (tank thresholds stored %d/%d C, not applied)\n",
                  boilerLowC, boilerHighC, tankLowC, tankHighC);
  }

  // Sensor modules, after the module-count choice is known:
  // the boiler module always, the tank module only in
  // two-module mode. In one-module mode D4 is held high so a
  // still-wired tank module stays deselected on the shared
  // software-SPI bus and never drives SDO.
  rtdBoiler.begin(PT100_WIRES);
  rtdBoiler.enable50Hz(true);   // 50 Hz rejection (Europe)
  if (tankEnabled()) {
    rtdTank.begin(PT100_WIRES);
    rtdTank.enable50Hz(true);
  } else {
    pinMode(D4, OUTPUT);
    digitalWrite(D4, HIGH);
  }
  if (peerPaired) {
    Serial.printf("Paired house box: %s\n", macToText(PEER_MAC).c_str());
  } else {
    Serial.println("Not paired yet: read the house box MAC on its screen and enter it in the setup portal");
  }
  // ESP-NOW-only needs a paired house box; unpaired always opens
  // the portal, even with stored Wi-Fi or a stored skip choice.
  espnowOnlyMode = peerPaired && !haveStored && loadSkipWifi();
#if USE_HARDCODED_WIFI
  if (!haveStored && HARDCODED_SSID[0] != '\0') {
    strncpy(storedSsid, HARDCODED_SSID, sizeof(storedSsid) - 1);
    strncpy(storedPassword, HARDCODED_PASSWORD, sizeof(storedPassword) - 1);
    haveStored = true;
    Serial.println("Using hard-coded Wi-Fi fallback credentials");
  }
#endif

  if (espnowOnlyMode) {
    // Persistent skip choice: ESP-NOW only on the fallback channel,
    // no access point, no portal, no Wi-Fi connection attempts.
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    setRadioChannel(FALLBACK_CHANNEL);
    Serial.printf("Wi-Fi setup skipped: ESP-NOW only on fallback channel %u\n",
                  currentChannel);
  } else if (haveStored && peerPaired) {
    // Normal client mode (paired house box known).
    WiFi.mode(WIFI_STA);
    WiFi.setPhyMode(WIFI_PHY_MODE_11N);  // normal Wi-Fi only (public)
    // Router channel (scan, no password needed) to align ESP-NOW on it,
    // even if the Wi-Fi connection fails afterwards.
    int32_t ch = scanChannelForSsid(storedSsid);
    setRadioChannel(ch > 0 ? (uint8_t)ch : FALLBACK_CHANNEL);
    Serial.printf("Radio channel selected: %u%s\n", currentChannel,
                  ch > 0 ? "" : " (router not found, fallback channel)");
  } else {
    // Setup portal: no credentials yet, or house box not paired
    // yet. The box is its own access point on FALLBACK_CHANNEL.
    // AP+STA mode lets the portal scan the surrounding networks
    // for the drop-down list. No ESP-NOW frame is sent while
    // unpaired (see measureAndSend).
    portalMode = true;
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(PORTAL_AP_NAME, nullptr, FALLBACK_CHANNEL);
    setRadioChannel(FALLBACK_CHANNEL);
    dnsServer.start(53, "*", WiFi.softAPIP());  // captive-portal redirect
    Serial.printf("Setup portal \"%s\" at http://%s/ (%s)\n",
                  PORTAL_AP_NAME, WiFi.softAPIP().toString().c_str(),
                  peerPaired ? "no stored Wi-Fi credentials"
                             : "house box MAC to enter");
  }

  if (esp_now_init() != 0) {
    Serial.println("ESP-NOW: initialization failed");
  } else {
    esp_now_set_self_role(ESP_NOW_ROLE_COMBO);
    esp_now_register_send_cb(onDataSent);
    refreshPeer(currentChannel);
  }

  if (espnowOnlyMode) {
    // No web server at all in ESP-NOW-only mode.
  } else if (portalMode) {
    server.on("/", handlePortalRoot);
    server.on("/save", HTTP_POST, handlePortalSave);
    server.on("/skip", HTTP_POST, handlePortalSkip);
    server.onNotFound(handlePortalRoot);  // captive-portal probes land on the form
    server.begin();
  } else {
    WiFi.begin(storedSsid, storedPassword);
    lastWifiTryAt = millis();
    server.on("/", handleRoot);
    server.on("/json", handleJson);
    server.on("/thresholds", HTTP_POST, handleThresholdsSave);
    server.begin();
  }
  lastHeartbeatAt = millis();
}

void loop() {
  unsigned long now = millis();

  // Measurement + ESP-NOW first: this is the job of the box, and it must
  // never wait behind Wi-Fi reconnection or web serving.
  if (!firstMeasureDone && now > 2000UL) {
    measureAndSend();
  } else if (firstMeasureDone && now - lastMeasureAt >= MEASURE_MS) {
    measureAndSend();
  } else if (haveLastPacket && !lastSendAcked &&
             now - lastFastResendAt >= FAST_RESEND_MS) {
    // No ack: the house box is probably searching for our
    // channel. Resend the last packet every 5 seconds (same seq,
    // fresh channel field) so about 12 seconds of listening per
    // channel are enough for it to find us. Measurements still
    // happen every minute above and refresh the packet.
    lastFastResendAt = now;
    lastPacket.channel = currentChannel;
    esp_now_send(peerMac(), (uint8_t*)&lastPacket, sizeof(lastPacket));
    if (++fastResendCount % 30 == 0) {
      Serial.printf("[ESP-NOW] still no ack after %lu fast resends (channel %u)\n",
                    (unsigned long)fastResendCount, currentChannel);
    }
  }

  // Serial heartbeat every 10 s, so a blocked loop is obvious in the
  // serial monitor (the [alive] lines stop) instead of silent.
  if (now - lastHeartbeatAt >= HEARTBEAT_MS) {
    lastHeartbeatAt = now;
    // Own MAC repeated in every heartbeat: readable even if the
    // startup lines were missed.
    Serial.printf("[alive] t=%lus channel=%u wifi=%s seq=%lu mac=%s\n",
                  now / 1000UL, currentChannel,
                  portalMode ? "portal" : espnowOnlyMode ? "disabled" :
                  (WiFi.status() == WL_CONNECTED ? "connected" : "not connected"),
                  (unsigned long)seqCounter, WiFi.macAddress().c_str());
  }

  if (espnowOnlyMode) {
    // ESP-NOW only: measurement above is the whole job.
    delay(10);
    return;
  }

  if (portalMode) {
    // Setup portal: serve the form, answer captive-portal DNS, keep
    // measuring and sending ESP-NOW on FALLBACK_CHANNEL (done above).
    dnsServer.processNextRequest();
    server.handleClient();
    if (restartPending && now >= restartAt) {
      Serial.println("Restarting as Wi-Fi client");
      ESP.restart();
    }
    delay(10);
    return;
  }

  server.handleClient();
  if (restartPending && now >= restartAt) {
    Serial.println("Restarting");
    ESP.restart();
  }
  if (otaStarted) {
    ArduinoOTA.handle();
    MDNS.update();  // keep chaudiere.local answering (ESP8266 mDNS
                    // responder needs regular update() calls)
  }

  // Wi-Fi connect / reconnect without blocking ESP-NOW: at most one
  // non-blocking attempt every WIFI_RETRY_MS, after the measurement above.
  if (WiFi.status() == WL_CONNECTED) {
    uint8_t ch = (uint8_t)WiFi.channel();
    if (ch != currentChannel) {
      // The router changed channel: follow it; the house box rescans
      // after 5 min without a frame and realigns by itself.
      currentChannel = ch;
      refreshPeer(ch);
      Serial.printf("Router on channel %u, ESP-NOW peer updated\n", ch);
    }
    if (!otaStarted) {
      // Same OTA setup as the BasicOTA example (which the IDE does
      // discover): hostname set before begin(), callbacks, then
      // begin() once Wi-Fi is connected. ArduinoOTA.begin() starts
      // the mDNS responder and announces the _arduino service.
      ArduinoOTA.setHostname("chaudiere");
      ArduinoOTA.onStart([]() { Serial.println("OTA update starting"); });
      ArduinoOTA.onEnd([]() { Serial.println("OTA update done, restarting"); });
      ArduinoOTA.onError([](ota_error_t error) {
        Serial.printf("OTA error %u\n", (unsigned)error);
      });
      ArduinoOTA.begin();
      otaStarted = true;
      Serial.print("Web page: http://");
      Serial.println(WiFi.localIP());
      Serial.println("OTA ready: network port \"chaudiere\" announced");
    }
  } else if (now - lastWifiTryAt >= WIFI_RETRY_MS) {
    lastWifiTryAt = now;
    otaStarted = false;  // re-announce OTA/mDNS after reconnection
    WiFi.disconnect();
    // Rescan the router channel before reconnecting: after a router
    // reboot the channel may have changed (seen 23/12/2026: box
    // moved from channel 11 to channel 1 and the old code, forcing
    // the last known channel, never reconnected). ESP-NOW follows
    // the new channel; the house box rescans and realigns itself.
    int32_t ch = scanChannelForSsid(storedSsid);
    if (ch > 0 && (uint8_t)ch != currentChannel) {
      setRadioChannel((uint8_t)ch);
      refreshPeer(currentChannel);
      Serial.printf("Router found on channel %u, ESP-NOW peer updated\n",
                    currentChannel);
    }
    // Reconnect with the SAME stored credentials, however often it
    // fails: an unplugged router must never trigger a reconfiguration.
    WiFi.setPhyMode(WIFI_PHY_MODE_11N);
    WiFi.begin(storedSsid, storedPassword);  // non-blocking, returns at once
  }

  delay(10);
}
