/*
  Author: Nova (Muse Spark 1.3), written at the request of BL08FR.
  Date: December 30, 2026 (public single-button version,
  one-or-two modules support added December 30, 2026; first
  version December 14, 2026, adjustable thresholds December 16,
  2026, boiler temperature blinking December 26, 2026).
  Radin Zen Boiler - HOUSE BOX (receiver)
  Wemos D1 (ESP8266) + 16x2 I2C LCD display (hd44780) + one digital push-button
  + passive HW-508 buzzer

  Requirements (BL08FR, December 14, 2026):
  - Receives boiler (+ hot-water tank, when fitted)
    temperatures via ESP-NOW, OFF Wi-Fi (no router
    connection). Packet version 4 carries the explicit
    moduleCount field (1 = boiler only, 2 = boiler + tank,
    December 30, 2026); versions 1 (boiler only), 2 and 3
    (boiler + tank) are still accepted. RE-FLASH BOTH BOXES
    when updating: an older house box rejects version 4
    frames (unknown size), so re-flash this box first, then
    the boiler box.
  - One-module mode (moduleCount == 1): there is no tank
    reading and no tank sensor fault, the tank thresholds
    are not applied and the tank temperature never blinks.
    The second LCD line then shows the boiler state
    (normal / LOW - reload / HIGH / sensor fault, or the
    30 min acknowledgement while it runs) instead of a tank
    line. Nothing is set on this box: the choice is made on
    the boiler box (setup portal or web page) and arrives
    in every frame.
  - Display off most of the time; turns on at a button press,
    or when a threshold is crossed. "On" = backlight + text,
    "off" = backlight cut + text hidden, see setScreen().
  - Thresholds: boiler 75 / 87 C, tank 50 / 100 C by default,
    adjustable on the boiler box (web page or setup portal)
    since December 16, 2026 and received in every ESP-NOW
    frame (packet version 3); nothing is set on this box.
    Older frames without thresholds keep the defaults.
  - The tank is NOT critical (December 15, 2026): no sound, no
    acknowledgement for it. Out of range or probe fault only makes
    the tank temperature blink on the display when consulted.
  - The boiler temperature also blinks on the display while it
    is outside its thresholds (December 26, 2026, BL08FR
    request), same style and period as the tank temperature.
    This is display only: the boiler alarm, buzzer and
    acknowledgement below are unchanged.
  - Restrained boiler alarm: two tones (880 Hz then 1320 Hz, 0.75 s each = 1.5 s),
    repeated every 60 s while the temperature is outside the thresholds.
  - Button press during the alarm: 30 min acknowledgement
    (beeps resume afterwards if still outside the thresholds).
  - Pairing (December 15, 2026, problem spotted by BL08FR): no MAC
    address is hard-coded any more. While unpaired, the screen
    stays on and alternates the waiting message with this box own
    MAC, to copy into the boiler box setup portal. This box then
    learns the boiler box MAC by itself from the first valid frame
    and stores it in EEPROM; afterwards only that boiler box is
    accepted. To pair a different boiler box, hold the button
    while powering this box on for about 3 seconds: pairing and
    remembered channel are erased.

  Library: hd44780 (the one from the Radin Tankloader).
  Arduino board: "LOLIN(WEMOS) D1 R2 & mini".

  Wiring (to be confirmed against the existing wiring):
    LCD I2C : SDA -> D2 (GPIO4), SCL -> D1 (GPIO5)
    Button : one momentary push-button between D6 (GPIO12) and GND,
             internal pull-up, no resistor. D6/GPIO12 is free here
             (LCD D1/D2, buzzer D5) and its boot level does not
             select the boot mode, so holding it at power-up is safe.
    Buzzer HW-508: '-' -> GND, '+' -> 3V3 (or 5V if too quiet),
                    'S' -> D5 (GPIO14)
*/

#include <ESP8266WiFi.h>
#include <espnow.h>
#include <string.h>           // memcmp(), for the unicast source check
#include <Wire.h>
#include <EEPROM.h>           // core library: remembers the last good channel
#include <hd44780.h>
#include <hd44780ioClass/hd44780_I2Cexp.h>

extern "C" {
#include <user_interface.h>
}

// Last channel that delivered a valid frame, kept in emulated
// EEPROM so the next startup tries it first. Defined here, before
// any function, because the Arduino prototype generator inserts
// function prototypes near the top of the sketch.
struct StoredChannel {
  uint32_t magic;
  uint8_t  channel;
  uint8_t  checksum;
};
static const uint32_t STORED_CHANNEL_MAGIC = 0x4348414EUL;  // "CHAN"

// Paired boiler-box MAC, learned from its first valid frame and
// stored in EEPROM (pairing, December 15, 2026).
struct StoredPeer {
  uint32_t magic;        // 0x50454552 = "PEER"
  uint8_t  mac[6];       // boiler box MAC
  uint8_t  reserved[2];
  uint32_t checksum;     // sum of all previous bytes
};
static const uint32_t STORED_PEER_MAGIC = 0x50454552UL;
static const int STORED_PEER_OFFSET = 64;

// ---------------- CONFIGURATION ---------------------------------------------
// Display language for the LCD screen: set LANGUAGE_FR to 1 for
// French, or LANGUAGE_EN to 1 for English (exactly one of them).
// The version delivered to BL08FR defaults to French (December 15,
// 2026, same as the boiler box portal); switching stays a
// one-line change here for the future public release. LCD texts are accent-free on purpose:
// the HD44780 character set does not carry French accents reliably.
// The serial monitor diagnostic stays in English either way.
#define LANGUAGE_FR 1
#define LANGUAGE_EN 0

// Display unit: set TEMP_UNIT_C to 1 for Celsius, or TEMP_UNIT_F
// to 1 for Fahrenheit (exactly one of them). Celsius by default
// for BL08FR; added December 15, 2026 at his request. Conversion
// is display-only: measurements, ESP-NOW packet and all thresholds
// stay in Celsius internally.
#define TEMP_UNIT_C 1
#define TEMP_UNIT_F 0

#if LANGUAGE_FR
#define TXT_LINK_LOST   "Liaison perdue"
#define TXT_CHANNEL     "canal "
#define TXT_BOILER_WAIT "Chaudiere..."
#define TXT_WAITING     "attente mesure"
#define TXT_SENSOR_FAULT "DEFAUT SONDE"
#define TXT_BOILER      "Chaudiere "
#define TXT_LOW         "BAS - recharger"
#define TXT_HIGH        "HAUT !"
#define TXT_NORMAL      "normal"
#define TXT_ACKED       "acquitte 30 min "
#define TXT_TANK_FAULT  "DEFAUT BALLON"
#define TXT_TANK_LOW    "BALLON BAS"
#define TXT_TANK_HIGH   "BALLON HAUT !"
#define TXT_CH_SHORT    "Chaudiere "
#define TXT_BA_SHORT    "Ballon    "
#define TXT_MAC_LABEL   "MAC boitier:"
#else
#define TXT_LINK_LOST   "Link lost"
#define TXT_CHANNEL     "channel "
#define TXT_BOILER_WAIT "Boiler..."
#define TXT_WAITING     "waiting measure"
#define TXT_SENSOR_FAULT "SENSOR FAULT"
#define TXT_BOILER      "Boiler "
#define TXT_LOW         "LOW - reload"
#define TXT_HIGH        "HIGH !"
#define TXT_NORMAL      "normal"
#define TXT_ACKED       "acked 30 min    "
#define TXT_TANK_FAULT  "TANK FAULT"
#define TXT_TANK_LOW    "TANK LOW"
#define TXT_TANK_HIGH   "TANK HIGH !"
#define TXT_CH_SHORT    "Boiler    "
#define TXT_BA_SHORT    "Tank      "
#define TXT_MAC_LABEL   "Box MAC:"
#endif
// No home SSID and no password in this box, ever. To find the
// boiler box channel it scans the visible Wi-Fi networks (no
// connection) and tries first the channels where access points
// actually are - the home router channel is one of them - then
// the remaining channels 1-13. Field case (December 14, 2026):
// the router was on channel 11 and the old blind 1-to-13 search,
// 70 s per channel because frames arrive once a minute, took far
// too long to reach it. The last channel that delivered a valid
// frame is also remembered in EEPROM and tried first at startup.

// ESP-NOW peer: the paired boiler box MAC, learned from its first
// valid frame and loaded from EEPROM at startup (pairing,
// December 15, 2026). Nothing is hard-coded here any more: a
// hard-coded MAC would make the project unusable for anyone else
// (problem spotted by BL08FR). While unpaired, any valid boiler
// frame is accepted once to learn its source MAC; afterwards
// only that boiler box is accepted. Unicast from the boiler box
// is required (broadcast never arrived, field test December 14,
// 2026), which is why this box own MAC is shown on its screen
// while unpaired, to be typed into the boiler box portal.
static uint8_t PEER_MAC[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
static bool peerPaired = false;   // true once PEER_MAC is known

// ---- Adjustable alarm thresholds (December 16, 2026) ----
// Set on the boiler box (drop-down menus on its web page and
// in its setup portal), stored there, and received here in
// every packet version 3 frame; nothing is set on this box.
// The defaults below apply until the first version 3 frame
// arrives, and keep applying with older boiler-box firmware.
// Ranges and the 5 C minimum gap mirror the boiler box menus
// and are re-checked here before received values are used.
static const int BOILER_THRESHOLD_MIN_C = 60;
static const int BOILER_THRESHOLD_MAX_C = 110;
static const int TANK_THRESHOLD_MIN_C   = 20;
static const int TANK_THRESHOLD_MAX_C   = 100;
static const int THRESHOLD_MIN_GAP_C    = 5;

// Thresholds currently in use, whole degrees Celsius.
static int boilerLowC  = 75;    // boiler LOW: reload below this
static int boilerHighC = 87;    // boiler HIGH: too hot above this
static int tankLowC    = 50;    // tank LOW (blink only, not critical)
static int tankHighC   = 100;   // tank HIGH (blink only, not critical)
static const float HYSTERESIS = 1.0f;  // boiler alarm clears 1 C inside

static const unsigned long BEEP_EVERY_MS   = 60000UL;        // one beep per minute
static const unsigned long ACK_MS          = 30UL * 60000UL; // acknowledgement duration
static const unsigned long SCREEN_ON_MS    = 15000UL;        // screen on-time after a button press
static const unsigned long LINK_LOST_MS    = 5UL * 60000UL;  // link considered lost after this
static const unsigned long SEARCH_AFTER_MS = 70000UL;        // start searching after ~1 missed frame
// Fast resend on the transmitter (December 15, 2026): without an
// ack it resends every 5 seconds, so about 12 seconds of listening per
// channel are enough to catch a frame; a full 13-channel cycle
// takes about 2.5 minutes instead of a quarter of an hour. The
// remembered channel and access-point channels still come first.
static const unsigned long CHANNEL_TRY_MS  = 12000UL;         // listen per channel while searching
static const unsigned long LINK_BEEP_MS    = 5UL * 60000UL;  // link-lost beep period

static const uint8_t BUZZER_PIN = D5;
static const uint16_t TONE1_HZ = 880;
static const uint16_t TONE2_HZ = 1320;
static const unsigned long TONE_MS = 750;   // 2 x 0.75 s = 1.5 s total

// One digital push-button on D6/GPIO12 to GND, internal pull-up
// (public version, December 30, 2026; replaces the analog button
// ladder inherited from the Radin Tankloader, kept in the
// personal build). Pressed = LOW. Debounce below.
static const uint8_t       BUTTON_PIN         = D6;     // GPIO12, boot-safe
static const unsigned long BUTTON_DEBOUNCE_MS = 50UL;   // stable-level time
static const unsigned long BUTTON_UNPAIR_MS   = 3000UL; // hold at power-up
// ----------------------------------------------------------------------------

static const uint32_t PACKET_MAGIC = 0x4741534FUL;

// Packet version 4 (December 30, 2026): version 3 layout plus
// the explicit moduleCount field (1 = boiler only, 2 = boiler
// + tank) appended at the end. Version 3 (December 16, 2026)
// was the version 2 layout plus the four adjustable
// thresholds. Versions 1 (boiler only), 2 (boiler + tank,
// default thresholds here) and 3 are still accepted below,
// so this box can be re-flashed first; BOTH boxes must be
// re-flashed when updating, because an older house box
// rejects version 4 frames (unknown size). In one-module
// mode tankTempC is NaN, tankOk and tankFault are 0 and the
// tank thresholds are stored values that must not be
// applied here: moduleCount == 1 governs.
struct __attribute__((packed)) Packet {
  uint32_t magic;
  uint8_t  version;
  float    tempC;
  uint8_t  sensorOk;
  uint8_t  fault;
  float    tankTempC;
  uint8_t  tankOk;
  uint8_t  tankFault;
  uint32_t seq;
  uint8_t  channel;
  uint8_t  boilerLow;   // thresholds in use, whole degrees C (v3)
  uint8_t  boilerHigh;
  uint8_t  tankLow;     // ignored if moduleCount == 1
  uint8_t  tankHigh;
  uint8_t  moduleCount; // 1 = boiler only, 2 = boiler + tank (v4)
};

// Version 3 layout, kept only to accept frames from a boiler
// box that has not been re-flashed yet (always two modules).
struct __attribute__((packed)) PacketV3 {
  uint32_t magic;
  uint8_t  version;
  float    tempC;
  uint8_t  sensorOk;
  uint8_t  fault;
  float    tankTempC;
  uint8_t  tankOk;
  uint8_t  tankFault;
  uint32_t seq;
  uint8_t  channel;
  uint8_t  boilerLow;
  uint8_t  boilerHigh;
  uint8_t  tankLow;
  uint8_t  tankHigh;
};

// Version 2 layout, kept only to accept frames from a boiler
// box that has not been re-flashed yet.
struct __attribute__((packed)) PacketV2 {
  uint32_t magic;
  uint8_t  version;
  float    tempC;
  uint8_t  sensorOk;
  uint8_t  fault;
  float    tankTempC;
  uint8_t  tankOk;
  uint8_t  tankFault;
  uint32_t seq;
  uint8_t  channel;
};

// Version 1 layout, kept only to accept frames from a boiler box
// that has not been re-flashed yet.
struct __attribute__((packed)) PacketV1 {
  uint32_t magic;
  float    tempC;
  uint8_t  sensorOk;
  uint8_t  fault;
  uint32_t seq;
  uint8_t  channel;
};

static hd44780_I2Cexp lcd;

static volatile bool     packetPending = false;
static Packet            pendingPacket;
static uint8_t           pendingSourceMac[6] = {0};  // sender of pendingPacket
static bool              havePacket = false;
static float             lastTempC = NAN;
static bool              lastSensorOk = false;
static uint8_t           lastFault = 0;
static float             lastTankTempC = NAN;
static bool              lastTankOk = false;
static uint8_t           moduleCount = 2;     // from the frame (v4); v1 = 1, v2/v3 = 2
static bool              tankEnabled = true;  // moduleCount == 2
static uint8_t           lastTankFault = 0;
static uint32_t          lastSeq = 0;
static unsigned long     lastPacketAt = 0;
static uint8_t           currentChannel = 6;
static uint8_t           rememberedChannel = 0;  // from EEPROM, 0 = none
static uint8_t           searchQueue[13];
static uint8_t           searchCount = 0;
static uint8_t           searchIndex = 0;
static bool              searching = false;
static unsigned long     channelSince = 0;       // when listening on currentChannel began

// ESP-NOW diagnostic counters (December 14, 2026 field test):
// the transmitter reported "send OK" every minute on channel 6 and
// this box, restarted on channel 6, received nothing at all. These
// counters distinguish "no frame ever arrives" (rxTotal stays 0)
// from "frames arrive but are rejected" (rxRejected grows).
// The receive callback only updates these volatile counters; all
// printing happens in loop(), never inside the callback.
static volatile uint32_t rxTotal        = 0;  // every frame seen by the callback
static volatile uint32_t rxRejected     = 0;  // frames rejected (size or magic)
static volatile uint8_t  lastRejectLen  = 0;  // length of the last rejected frame
static volatile uint8_t  lastRejectWhy  = 0;  // 1 = size, 2 = magic, 3 = source, 4 = module count
static volatile bool     rejectPending  = false; // a rejection waits to be printed
static uint8_t           broadcastMac[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

// Unicast peer once paired; broadcast placeholder while unpaired,
// so frames addressed to this box are received and can teach it
// the boiler box MAC.
static bool unicastConfigured() {
  return peerPaired;
}
static uint8_t* peerMac() {
  return unicastConfigured() ? PEER_MAC : broadcastMac;
}

static bool              alarmActive = false;   // boiler outside thresholds (or boiler probe fault)
static bool              tankBlink = false;     // tank out of range or fault: blink, no sound
static bool              boilerBlink = false;   // boiler out of range: blink (December 26, 2026)
static bool              blinkPhase = true;     // true = blinking values visible
static unsigned long     lastBlinkAt = 0;
static bool              linkLost = false;
static unsigned long     ackUntil = 0;
static unsigned long     lastBeepAt = 0;
static bool              beepedOnce = false;
static unsigned long     screenUntil = 0;
static bool              screenOn = false;

// Two-tone pattern state (non-blocking)
static uint8_t           beepStage = 0;         // 0 idle, 1 tone1, 2 tone2
static unsigned long     beepStageAt = 0;

static void setRadioChannel(uint8_t ch) {
  if (ch < 1 || ch > 13) ch = 6;
  wifi_promiscuous_enable(1);
  wifi_set_channel(ch);
  wifi_promiscuous_enable(0);
  currentChannel = ch;
}

static uint8_t storedChannelChecksum(const StoredChannel& c) {
  const uint8_t* b = (const uint8_t*)&c;
  uint8_t sum = 0;
  for (size_t i = 0; i < offsetof(StoredChannel, checksum); i++) sum += b[i];
  return sum;
}

static uint8_t loadRememberedChannel() {
  EEPROM.begin(512);
  StoredChannel c;
  EEPROM.get(0, c);
  EEPROM.end();
  if (c.magic == STORED_CHANNEL_MAGIC &&
      c.checksum == storedChannelChecksum(c) &&
      c.channel >= 1 && c.channel <= 13) {
    return c.channel;
  }
  return 0;
}

static void saveRememberedChannel(uint8_t ch) {
  if (ch < 1 || ch > 13 || ch == rememberedChannel) return;
  StoredChannel c;
  c.magic = STORED_CHANNEL_MAGIC;
  c.channel = ch;
  c.checksum = storedChannelChecksum(c);
  EEPROM.begin(512);
  EEPROM.put(0, c);
  EEPROM.commit();
  EEPROM.end();
  rememberedChannel = ch;
  Serial.printf("Channel %u remembered in EEPROM\n", ch);
}

static uint32_t storedPeerChecksum(const StoredPeer& p) {
  const uint8_t* b = (const uint8_t*)&p;
  uint32_t sum = 0;
  for (size_t i = 0; i < offsetof(StoredPeer, checksum); i++) sum += b[i];
  return sum;
}

// Loads the paired boiler-box MAC into PEER_MAC. Returns true only
// if a valid record was found. Never erases anything.
static bool loadStoredPeer() {
  EEPROM.begin(512);
  StoredPeer p;
  EEPROM.get(STORED_PEER_OFFSET, p);
  EEPROM.end();
  if (p.magic != STORED_PEER_MAGIC) return false;
  if (p.checksum != storedPeerChecksum(p)) return false;
  bool allZero = true, allOnes = true;
  for (int i = 0; i < 6; i++) {
    if (p.mac[i] != 0x00) allZero = false;
    if (p.mac[i] != 0xFF) allOnes = false;
  }
  if (allZero || allOnes || (p.mac[0] & 0x01) != 0) return false;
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

// Erases pairing and remembered channel. Called ONLY when a button
// is held at power-up (deliberate gesture, see setup()).
static void erasePairing() {
  EEPROM.begin(512);
  for (size_t i = 0; i < sizeof(StoredPeer); i++)
    EEPROM.write(STORED_PEER_OFFSET + i, 0);
  for (size_t i = 0; i < sizeof(StoredChannel); i++)
    EEPROM.write(i, 0);
  EEPROM.commit();
  EEPROM.end();
  memset(PEER_MAC, 0xFF, 6);
  peerPaired = false;
  rememberedChannel = 0;
}

// Builds the ordered list of channels to try:
//   1. the remembered channel (last valid frame), if any;
//   2. distinct channels where access points were seen in a scan,
//      strongest signal first (the home router is among them,
//      no SSID needed);
//   3. every remaining channel 1-13, as a fallback.
// Scanning needs no connection and no password.
static void buildSearchQueue() {
  searchCount = 0;
  bool queued[14] = {false};
  if (rememberedChannel >= 1 && rememberedChannel <= 13) {
    searchQueue[searchCount++] = rememberedChannel;
    queued[rememberedChannel] = true;
  }
  int bestRssi[14];
  for (int ch = 1; ch <= 13; ch++) bestRssi[ch] = -1000;
  int n = WiFi.scanNetworks();
  for (int i = 0; i < n; i++) {
    int ch = WiFi.channel(i);
    int rssi = WiFi.RSSI(i);
    if (ch >= 1 && ch <= 13 && rssi > bestRssi[ch]) bestRssi[ch] = rssi;
  }
  WiFi.scanDelete();
  // Distinct access-point channels, strongest first (simple sort,
  // at most 13 entries).
  for (;;) {
    int bestCh = 0;
    for (int ch = 1; ch <= 13; ch++) {
      if (!queued[ch] && bestRssi[ch] > -1000 &&
          (bestCh == 0 || bestRssi[ch] > bestRssi[bestCh])) {
        bestCh = ch;
      }
    }
    if (bestCh == 0) break;
    searchQueue[searchCount++] = (uint8_t)bestCh;
    queued[bestCh] = true;
  }
  for (int ch = 1; ch <= 13; ch++) {
    if (!queued[ch]) searchQueue[searchCount++] = (uint8_t)ch;
  }
  Serial.print("Channel search order:");
  for (int i = 0; i < searchCount; i++) Serial.printf(" %u", searchQueue[i]);
  Serial.println();
}

// ESP-NOW setup, aligned with the transmitter: COMBO role on both
// boxes, and the broadcast peer registered here too, on the current
// channel. Field test (December 14, 2026): with SLAVE role and no
// peer registered, this box never received the transmitter's
// broadcast frames, although both were on channel 6. This function
// is called again after every channel change, so the broadcast peer
// is always re-registered on the channel actually being listened to.
static void initEspNow() {
  static bool initialized = false;
  if (initialized) esp_now_deinit();
  initialized = true;
  if (esp_now_init() != 0) {
    Serial.println("ESP-NOW: initialization failed");
    return;
  }
  esp_now_set_self_role(ESP_NOW_ROLE_COMBO);
  int peerRc = esp_now_add_peer(peerMac(), ESP_NOW_ROLE_COMBO,
                                currentChannel, NULL, 0);
  Serial.printf("ESP-NOW ready: COMBO role, %s peer %02X:%02X:%02X:%02X:%02X:%02X on channel %u (rc=%d)\n",
                unicastConfigured() ? "unicast" : "broadcast",
                peerMac()[0], peerMac()[1], peerMac()[2],
                peerMac()[3], peerMac()[4], peerMac()[5],
                currentChannel, peerRc);
  esp_now_register_recv_cb([](uint8_t* mac, uint8_t* data, uint8_t len) {
    rxTotal++;
    // Once paired, only accept frames from that boiler box. While
    // unpaired, accept a valid frame from any sender: its source
    // MAC is how this box learns its boiler box (pairing).
    if (peerPaired && memcmp(mac, PEER_MAC, 6) != 0) {
      rxRejected++;
      lastRejectLen = len;
      lastRejectWhy = 3;          // wrong source MAC
      rejectPending = true;
      return;
    }
    if (len != sizeof(Packet) && len != sizeof(PacketV3) &&
        len != sizeof(PacketV2) && len != sizeof(PacketV1)) {
      rxRejected++;
      lastRejectLen = len;
      lastRejectWhy = 1;          // wrong size
      rejectPending = true;
      return;
    }
    Packet p;
    memset(&p, 0, sizeof(p));
    if (len == sizeof(PacketV1)) {
      PacketV1 old;
      memcpy(&old, data, sizeof(old));
      p.magic = old.magic;
      p.version = 1;
      p.tempC = old.tempC;
      p.sensorOk = old.sensorOk;
      p.fault = old.fault;
      p.tankTempC = NAN;
      p.tankOk = 0;
      p.tankFault = 0;
      p.seq = old.seq;
      p.channel = old.channel;
      p.moduleCount = 1;   // version 1 was boiler only
    } else if (len == sizeof(PacketV2)) {
      PacketV2 old;
      memcpy(&old, data, sizeof(old));
      p.magic = old.magic;
      p.version = old.version;
      p.tempC = old.tempC;
      p.sensorOk = old.sensorOk;
      p.fault = old.fault;
      p.tankTempC = old.tankTempC;
      p.tankOk = old.tankOk;
      p.tankFault = old.tankFault;
      p.seq = old.seq;
      p.channel = old.channel;
      p.moduleCount = 2;   // version 2 always carried the tank
      // No thresholds in version 2: zeroes here, ignored below
      // (version < 3), the defaults in use stay untouched.
    } else if (len == sizeof(PacketV3)) {
      PacketV3 old;
      memcpy(&old, data, sizeof(old));
      p.magic = old.magic;
      p.version = old.version;
      p.tempC = old.tempC;
      p.sensorOk = old.sensorOk;
      p.fault = old.fault;
      p.tankTempC = old.tankTempC;
      p.tankOk = old.tankOk;
      p.tankFault = old.tankFault;
      p.seq = old.seq;
      p.channel = old.channel;
      p.boilerLow = old.boilerLow;
      p.boilerHigh = old.boilerHigh;
      p.tankLow = old.tankLow;
      p.tankHigh = old.tankHigh;
      p.moduleCount = 2;   // version 3 always carried the tank
    } else {
      memcpy(&p, data, sizeof(p));   // version 4, moduleCount included
    }
    if (p.magic != PACKET_MAGIC) {
      rxRejected++;
      lastRejectLen = len;
      lastRejectWhy = 2;          // wrong magic
      rejectPending = true;
      return;
    }
    if (p.moduleCount != 1 && p.moduleCount != 2) {
      rxRejected++;
      lastRejectLen = len;
      lastRejectWhy = 4;          // invalid module count
      rejectPending = true;
      return;
    }
    memcpy(pendingSourceMac, mac, 6);
    pendingPacket = p;
    packetPending = true;
  });
}

// Starts (or restarts) the channel search: scan, build the
// priority queue, listen on its first channel.
static void startSearch() {
  buildSearchQueue();
  searchIndex = 0;
  searching = true;
  setRadioChannel(searchQueue[0]);
  initEspNow();
  channelSince = millis();
  Serial.printf("Searching: listening on channel %u\n", currentChannel);
}

// Moves to the next channel in the queue; when the queue is
// exhausted, rescans and starts a fresh cycle (the router may
// have changed channel, or come back, in the meantime).
static void advanceSearch() {
  searchIndex++;
  if (searchIndex >= searchCount) {
    Serial.println("Search cycle done, rescanning");
    startSearch();
    return;
  }
  setRadioChannel(searchQueue[searchIndex]);
  initEspNow();
  channelSince = millis();
  Serial.printf("Searching: listening on channel %u\n", currentChannel);
}

// Display-only conversion. Fahrenheit values are shown without a
// decimal so both temperatures still fit the 16-column LCD:
// "Ch:82.3 Ba:82.0" in Celsius (15 chars), "Ch:180 Ba:180" in
// Fahrenheit (13 chars) - with one decimal, three-digit values
// such as 212.0 would overflow the line.
static float displayTemp(float tempC) {
#if TEMP_UNIT_F
  return tempC * 9.0f / 5.0f + 32.0f;
#else
  return tempC;
#endif
}
static void printDisplayTemp(float tempC) {
  // Rounded, no decimals in either unit (see drawScreen).
  lcd.print(displayTemp(tempC), 0);
}

// Fault code after the 10-character label: "ERR FF" is exactly
// 6 characters, filling the 16 columns without overflowing.
// Two hex digits, zero-padded (the MAX31865 fault register).
static void printFault(uint8_t fault) {
  lcd.print("ERR ");
  if (fault < 0x10) lcd.print("0");
  lcd.print(fault, HEX);
}

// While unpaired the waiting screen alternates with this box own
// MAC (idea from BL08FR, December 15, 2026), so it can be copied
// into the boiler box setup portal. A full MAC with colons is 17
// characters, one more than the 16 LCD columns, so it is shown
// grouped without colons, "A1B2 C3D4 E5F6" (14 characters); the
// portal accepts it exactly as shown, separators optional.
static bool macScreenPhase = false;  // false waiting, true MAC

static void drawScreen() {
  lcd.clear();
  lcd.setCursor(0, 0);
  if (!peerPaired && !havePacket) {
    if (!macScreenPhase) {
      lcd.print(TXT_BOILER_WAIT);
      lcd.setCursor(0, 1);
      lcd.print(TXT_WAITING);
    } else {
      uint8_t own[6];
      WiFi.macAddress(own);
      lcd.print(TXT_MAC_LABEL);
      lcd.setCursor(0, 1);
      for (int i = 0; i < 6; i++) {
        if (own[i] < 0x10) lcd.print("0");
        lcd.print(own[i], HEX);
        if (i == 1 || i == 3) lcd.print(" ");
      }
    }
    return;
  }
  if (linkLost) {
    lcd.print(TXT_LINK_LOST);
    lcd.setCursor(0, 1);
    lcd.print(TXT_CHANNEL);
    lcd.print(currentChannel);
    return;
  }
  if (!havePacket) {
    lcd.print(TXT_BOILER_WAIT);
    lcd.setCursor(0, 1);
    lcd.print(TXT_WAITING);
    return;
  }
  // Layout since December 15, 2026 (BL08FR request): one
  // temperature per line so the labels can be written in full
  // instead of abbreviations:
  //   "Chaudiere 82C"   / "Ballon    82C"     (Celsius)
  //   "Boiler    180F"  / "Tank      180F"    (Fahrenheit)
  // Temperatures are shown rounded, without decimals (BL08FR,
  // December 15, 2026: decimals are useless here and the space
  // is better spent on the labels). A faulty probe shows
  // "ERR FF" after its label, e.g. "Chaudiere ERR FF": the
  // label is 10 characters, so "ERR 0xFF" (8 more) would make
  // 18 and overflow the 16 columns, cutting off the fault code
  // (bug seen on December 15, 2026). The "0x" prefix is dropped
  // and the code is printed as two hex digits. In two-module
  // mode the boiler state texts (BAS/HAUT/normal, acquitte)
  // have no line of their own: the temperatures themselves,
  // the ERR lines and the buzzer carry that information. In
  // one-module mode (December 30, 2026) there is no tank line
  // at all - no "Ballon --", no tank ERR, no tank blinking -
  // and the second line shows the boiler state instead:
  // "normal", "BAS - recharger", "HAUT !", "DEFAUT SONDE",
  // or the acknowledgement while it runs. Version 1 frames
  // (boiler only) get the same one-module display.
  lcd.print(TXT_CH_SHORT);
  if (boilerBlink && !blinkPhase) lcd.print("      ");  // blink off phase
  else if (lastSensorOk) {
    printDisplayTemp(lastTempC);
    lcd.print(TEMP_UNIT_F ? "F" : "C");
  } else {
    printFault(lastFault);
  }
  lcd.setCursor(0, 1);
  if (!tankEnabled) {
    // One module: boiler state on the second line. The
    // acknowledgement wins while it runs, so a button press
    // is visibly confirmed; the state returns afterwards.
    if (alarmActive && millis() < ackUntil) lcd.print(TXT_ACKED);
    else if (!lastSensorOk) lcd.print(TXT_SENSOR_FAULT);
    else if (lastTempC < (float)boilerLowC) lcd.print(TXT_LOW);
    else if (lastTempC > (float)boilerHighC) lcd.print(TXT_HIGH);
    else lcd.print(TXT_NORMAL);
    return;
  }
  lcd.print(TXT_BA_SHORT);
  if (tankBlink && !blinkPhase) lcd.print("      ");  // blink off phase
  else if (lastTankOk) {
    printDisplayTemp(lastTankTempC);
    lcd.print(TEMP_UNIT_F ? "F" : "C");
  } else {
    printFault(lastTankFault);
  }
}

// Normal backlight control, now that the hardware is healthy.
// History (December 14, 2026): the display stayed very dim and
// backlight()/noBacklight()/setBacklight() seemed to have no
// reliable effect (only occasional brief flashes), which led to a
// temporary noDisplay()-only strategy. The permanent-backlight
// diagnostic (diagnostic_retroeclairage.ino) then proved the real
// cause: bad solder joints on the LCD (too little solder from the
// factory). Pressing the display edge lit the backlight, releasing
// it cut it again. BL08FR reworked the solder joints the same day
// and the backlight now responds correctly, so this sketch is back
// to normal control: "screen on" = lcd.backlight() + lcd.display()
// + redraw, "screen off" = lcd.noBacklight() + lcd.noDisplay().
static void setScreen(bool on) {
  if (on == screenOn) return;
  screenOn = on;
  if (on) { lcd.backlight(); lcd.display(); drawScreen(); }
  else    { lcd.noBacklight(); lcd.noDisplay(); }
}

static void startBeep() {
  beepStage = 1;
  beepStageAt = millis();
  tone(BUZZER_PIN, TONE1_HZ);
  lastBeepAt = millis();
  beepedOnce = true;
}

static void updateBeep() {
  if (beepStage == 0) return;
  unsigned long now = millis();
  if (beepStage == 1 && now - beepStageAt >= TONE_MS) {
    beepStage = 2;
    beepStageAt = now;
    tone(BUZZER_PIN, TONE2_HZ);
  } else if (beepStage == 2 && now - beepStageAt >= TONE_MS) {
    beepStage = 0;
    noTone(BUZZER_PIN);
  }
}

// Returns true once per real press, after LOW stayed stable for
// BUTTON_DEBOUNCE_MS; release must be stable too, no double-ack.
static bool readButtonEdge() {
  static bool stablePressed = false, lastRawPressed = false;
  static unsigned long rawChangedAt = 0;
  bool rawPressed = (digitalRead(BUTTON_PIN) == LOW);
  unsigned long now = millis();
  if (rawPressed != lastRawPressed) { lastRawPressed = rawPressed; rawChangedAt = now; }
  if (rawPressed != stablePressed && now - rawChangedAt >= BUTTON_DEBOUNCE_MS) {
    stablePressed = rawPressed;
    if (stablePressed) return true;
  }
  return false;
}

// Same validity rules as the boiler box menus (ranges and 5 C
// minimum gap), re-checked here before received thresholds
// are used, so a corrupted frame can never set a wild alarm.
static bool boilerThresholdsValid(int bLow, int bHigh) {
  return bLow  >= BOILER_THRESHOLD_MIN_C && bLow  <= BOILER_THRESHOLD_MAX_C &&
         bHigh >= BOILER_THRESHOLD_MIN_C && bHigh <= BOILER_THRESHOLD_MAX_C &&
         bHigh - bLow >= THRESHOLD_MIN_GAP_C;
}

static bool thresholdsValid(int bLow, int bHigh, int tLow, int tHigh) {
  return boilerThresholdsValid(bLow, bHigh) &&
         tLow  >= TANK_THRESHOLD_MIN_C   && tLow  <= TANK_THRESHOLD_MAX_C &&
         tHigh >= TANK_THRESHOLD_MIN_C   && tHigh <= TANK_THRESHOLD_MAX_C &&
         tHigh - tLow >= THRESHOLD_MIN_GAP_C;
}

void setup() {
  Serial.begin(115200);
  // Wait for the USB-serial enumeration: with a shorter delay the
  // first startup lines (including the station MAC) are lost when
  // the board is plugged in with the serial monitor already open.
  delay(1000);
  Serial.println("\nHouse box - starting");
  Serial.print("Station MAC: "); Serial.println(WiFi.macAddress());

  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  noTone(BUZZER_PIN);

  lcd.begin(16, 2);
  // Startup check: keep the display lit for the first 15 s so the
  // backlight and the waiting message can be verified at every
  // power-up. Afterwards: off, except button press or alarm.
  screenOn = false;
  screenUntil = millis() + SCREEN_ON_MS;
  setScreen(true);

  WiFi.mode(WIFI_STA);
  WiFi.persistent(false);
  WiFi.disconnect();

  // Deliberate unpairing: hold the button at power-up, D6 LOW
  // steadily for BUTTON_UNPAIR_MS erases pairing + channel.
  {
    bool held = true; unsigned long t0 = millis();
    while (millis() - t0 < BUTTON_UNPAIR_MS) {
      if (digitalRead(BUTTON_PIN) != LOW) { held = false; break; }
      delay(10);
    }
    if (held) { erasePairing(); Serial.println("Button held at power-up: pairing erased"); }
  }
  loadStoredPeer();
  if (peerPaired) {
    Serial.printf("Paired boiler box: %02X:%02X:%02X:%02X:%02X:%02X\n",
                  PEER_MAC[0], PEER_MAC[1], PEER_MAC[2],
                  PEER_MAC[3], PEER_MAC[4], PEER_MAC[5]);
  } else {
    Serial.println("Not paired yet: own MAC alternates on screen, enter it in the boiler box portal");
  }
  rememberedChannel = loadRememberedChannel();
  if (rememberedChannel) {
    Serial.printf("Remembered channel from EEPROM: %u\n", rememberedChannel);
  }
  // Scan the visible networks and listen in priority order:
  // remembered channel first, then access-point channels, then
  // the rest. Stops as soon as a valid frame arrives.
  startSearch();
  lastPacketAt = millis();    // startup grace period before "link lost"
}

void loop() {
  unsigned long now = millis();
  updateBeep();

  // --- ESP-NOW diagnostics: rejected frames + 10 s heartbeat ---
  if (rejectPending) {
    rejectPending = false;
    Serial.printf("[rx] frame rejected: len=%u reason=%s (total=%lu rejected=%lu)\n",
                  (unsigned)lastRejectLen,
                  lastRejectWhy == 1 ? "wrong size" : (lastRejectWhy == 2 ? "wrong magic" : (lastRejectWhy == 4 ? "invalid module count" : "wrong source MAC")),
                  (unsigned long)rxTotal, (unsigned long)rxRejected);
  }
  static unsigned long lastHeartbeatAt = 0;
  if (now - lastHeartbeatAt >= 10000UL) {
    lastHeartbeatAt = now;
    // Own MAC repeated in every heartbeat: readable even if the
    // startup lines were missed.
    Serial.printf("[alive] t=%lus channel=%u rx=%lu rejected=%lu link=%s paired=%s mac=%s\n",
                  now / 1000UL, currentChannel,
                  (unsigned long)rxTotal, (unsigned long)rxRejected,
                  linkLost ? "lost" : (havePacket ? "ok" : "waiting"),
                  peerPaired ? "yes" : "no",
                  WiFi.macAddress().c_str());
  }

  // --- Reception ---
  if (packetPending) {
    packetPending = false;
    Packet p = pendingPacket;
    havePacket = true;
    lastTempC = p.tempC;
    lastSensorOk = p.sensorOk != 0;
    lastFault = p.fault;
    // Module count (packet v4, December 30, 2026; synthesised
    // for older frames in the receive callback: v1 = 1,
    // v2/v3 = 2). In one-module mode the tank fields are
    // forced clean here too, whatever arrived: no tank
    // temperature, no tank fault, nothing to blink.
    if (p.moduleCount != moduleCount) {
      Serial.printf("Module count from boiler box: %u (%s)\n",
                    p.moduleCount,
                    p.moduleCount == 2 ? "boiler + tank" : "boiler only");
    }
    moduleCount = p.moduleCount;
    tankEnabled = (moduleCount == 2);
    lastTankTempC = tankEnabled ? p.tankTempC : NAN;
    lastTankOk = tankEnabled && p.tankOk != 0;
    lastTankFault = tankEnabled ? p.tankFault : 0;
    // Adjustable thresholds (packet v3+): adopt the values set
    // on the boiler box after re-checking them; older frames
    // or invalid values leave the thresholds in use untouched.
    // In one-module mode only the boiler thresholds are
    // checked and adopted: the tank thresholds in the frame
    // are stored values on the boiler box and are not applied
    // here.
    if (p.version >= 3 && tankEnabled &&
        thresholdsValid(p.boilerLow, p.boilerHigh, p.tankLow, p.tankHigh) &&
        (p.boilerLow != boilerLowC || p.boilerHigh != boilerHighC ||
         p.tankLow != tankLowC || p.tankHigh != tankHighC)) {
      boilerLowC  = p.boilerLow;
      boilerHighC = p.boilerHigh;
      tankLowC    = p.tankLow;
      tankHighC   = p.tankHigh;
      Serial.printf("Thresholds updated from boiler box: boiler %d/%d C, tank %d/%d C\n",
                    boilerLowC, boilerHighC, tankLowC, tankHighC);
    } else if (p.version >= 3 && !tankEnabled &&
               boilerThresholdsValid(p.boilerLow, p.boilerHigh) &&
               (p.boilerLow != boilerLowC || p.boilerHigh != boilerHighC)) {
      boilerLowC  = p.boilerLow;
      boilerHighC = p.boilerHigh;
      Serial.printf("Thresholds updated from boiler box: boiler %d/%d C (1 module, tank thresholds not applied)\n",
                    boilerLowC, boilerHighC);
    }
    lastSeq = p.seq;
    lastPacketAt = now;
    searching = false;
    if (!peerPaired) {
      // First valid frame: learn and store the boiler box MAC,
      // then re-register the ESP-NOW peer as unicast.
      saveStoredPeer(pendingSourceMac);
      Serial.printf("Paired with boiler box %02X:%02X:%02X:%02X:%02X:%02X (learned from first frame)\n",
                    PEER_MAC[0], PEER_MAC[1], PEER_MAC[2],
                    PEER_MAC[3], PEER_MAC[4], PEER_MAC[5]);
      initEspNow();
    }
    saveRememberedChannel(currentChannel);
    if (linkLost) { linkLost = false; beepedOnce = false; }
    if (tankEnabled) {
      Serial.printf("[received #%lu] boiler %.1f C ok=%d | tank %.1f C ok=%d modules=%u channel=%u\n",
                    (unsigned long)p.seq, p.tempC, lastSensorOk ? 1 : 0,
                    p.tankTempC, lastTankOk ? 1 : 0, moduleCount, p.channel);
    } else {
      Serial.printf("[received #%lu] boiler %.1f C ok=%d | tank disabled (1 module) channel=%u\n",
                    (unsigned long)p.seq, p.tempC, lastSensorOk ? 1 : 0,
                    p.channel);
    }

    // Boiler alarm with hysteresis: triggers outside the
    // thresholds in use (75/87 C by default, adjustable on the
    // boiler box since December 16, 2026), clears 1 C inside
    // them, boiler probe fault alarms too, beeps + 30 min
    // button acknowledgement. Tank (December 15, 2026): NOT
    // critical, so no sound and no acknowledgement; out of its
    // thresholds (50/100 C by default) or probe fault only sets
    // tankBlink, the tank temperature blinks on the display
    // when consulted. In one-module mode (and on version 1
    // frames) only the boiler side is judged: tankBlink stays
    // false, no tank fault, no tank blinking.
    tankBlink = tankEnabled &&
                (!lastTankOk ||
                 lastTankTempC < (float)tankLowC ||
                 lastTankTempC > (float)tankHighC);
    // Boiler temperature blinking (December 26, 2026): purely
    // visual, same style as the tank. Judged on the thresholds
    // received in the frame, without the alarm hysteresis, so
    // the value stops blinking as soon as it is back in range.
    // A probe fault keeps showing its ERR code steadily.
    boilerBlink = lastSensorOk &&
                  (lastTempC < (float)boilerLowC ||
                   lastTempC > (float)boilerHighC);
    bool boilerRangeAlarm = lastSensorOk &&
                            (lastTempC < (float)boilerLowC ||
                             lastTempC > (float)boilerHighC);
    bool boilerClear = lastSensorOk &&
                       lastTempC >= (float)boilerLowC + HYSTERESIS &&
                       lastTempC <= (float)boilerHighC - HYSTERESIS;
    if (!lastSensorOk || boilerRangeAlarm) {
      if (!alarmActive) beepedOnce = false;  // first beep immediately
      alarmActive = true;
    } else if (alarmActive && boilerClear) {
      alarmActive = false;
      ackUntil = 0;
      beepedOnce = false;
    }
    if (screenOn) drawScreen();
  }

  // --- Link loss + channel search ---
  if (peerPaired && now - lastPacketAt > LINK_LOST_MS && !linkLost) {
    linkLost = true;
    beepedOnce = false;
    Serial.println("Link lost (> 5 min without a frame)");
  }
  // Search starts earlier than the link-lost alarm (after about
  // one missed frame; by then the transmitter has seen a "no ack"
  // and switched to resending every 5 seconds) so recovery is fast
  // if the router changed channel. Each channel is tried for
  // CHANNEL_TRY_MS, a few resend periods. The queue puts the
  // remembered channel and the access-point channels first, so
  // the right channel is normally reached in the first tries.
  if (!searching && now - lastPacketAt > SEARCH_AFTER_MS) {
    Serial.println("No frame for a while: starting channel search");
    startSearch();
    if (screenOn) drawScreen();
  }
  if (searching && now - channelSince > CHANNEL_TRY_MS) {
    advanceSearch();
    if (screenOn) drawScreen();
  }

  // --- Button: wake display / acknowledge ---
  if (readButtonEdge()) {
    screenUntil = now + SCREEN_ON_MS;
    setScreen(true);
    lcd.backlight(); // force lit, even if screenOn was already true
    lcd.display();   // force visible, even if screenOn was already true
    drawScreen();
    if ((alarmActive || linkLost) && now >= ackUntil) {
      ackUntil = now + ACK_MS;
      if (beepStage != 0) { beepStage = 0; noTone(BUZZER_PIN); }
      Serial.println("Alarm acknowledged for 30 min");
      drawScreen();
    }
  }

  // --- Beeps ---
  bool wantBeep = (alarmActive || linkLost) && now >= ackUntil;
  unsigned long beepPeriod = linkLost && !alarmActive ? LINK_BEEP_MS
                                                      : BEEP_EVERY_MS;
  if (wantBeep && beepStage == 0 &&
      (!beepedOnce || now - lastBeepAt >= beepPeriod)) {
    startBeep();
  }

  // --- Temperature blink: toggle the out-of-range values
  // (tank, and boiler since December 26, 2026) twice a second,
  // only while the screen is being consulted. Both share one
  // phase, so they blink together. No sound, no ack. ---
  if ((tankBlink || boilerBlink) && screenOn &&
      now - lastBlinkAt >= 500UL) {
    lastBlinkAt = now;
    blinkPhase = !blinkPhase;
    drawScreen();
  }
  if (!tankBlink && !boilerBlink) blinkPhase = true;

  // --- Unpaired: alternate waiting / own MAC every 3 seconds ---
  static unsigned long lastMacFlipAt = 0;
  if (!peerPaired && !havePacket && now - lastMacFlipAt >= 3000UL) {
    lastMacFlipAt = now;
    macScreenPhase = !macScreenPhase;
    if (screenOn) drawScreen();
  }

  // --- Display: on if unacknowledged alarm, after a button press,
  // or while unpaired (the MAC must stay readable for pairing) ---
  bool shouldShow = ((alarmActive || linkLost) && now >= ackUntil) ||
                    (!peerPaired && !havePacket);
  if (shouldShow || now < screenUntil) setScreen(true);
  else setScreen(false);

  delay(10);
}
