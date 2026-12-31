/*
  Author: Nova (Muse Spark 1.3), written at the request of BL08FR.
  Date: December 14, 2026 (fault thresholds fixed December 23, 2026).

  max31865_pt100.h - minimal, self-contained MAX31865 driver for a PT100
  probe, written from the MAX31865 datasheet (Analog Devices).

  Why this file exists: BL08FR does not want the boiler firmware to depend
  on a library installed in the Arduino IDE, because such a library can be
  updated one day and break a sketch that has not changed. So everything
  needed to talk to the MAX31865 lives in this single header tab. Keep this
  file in the SAME folder as boiler_transmitter.ino: the Arduino IDE opens
  it as a tab next to the sketch, and #include "max31865_pt100.h" finds it.
  No library to install, nothing to update.

  What it does:
    - Talks to the MAX31865 with a software (bit-bang) SPI on any 4 pins.
      Software SPI is deliberate: one measurement per minute needs no speed,
      and it avoids any conflict with the ESP8266 hardware SPI or with
      other devices that might share those pins later.
      SPI mode: the MAX31865 uses CPHA = 1 (modes 1 and 3); this driver
      uses mode 3, i.e. clock idle high, data set while the clock is low
      and sampled on the rising edge.
    - Continuous (automatic) conversion, VBIAS on, 50 Hz mains rejection
      by default (France / Europe), 2/3/4-wire probe selectable.
    - Reads the 15-bit RTD value, the fault status register, and clears
      faults on request.
    - Converts resistance to temperature with the Callendar-Van Dusen
      equation (standard IEC 60751 coefficients for a PT100).

  Wiring used by the boiler box (Wemos D1, ESP8266):
    MAX31865 CS  -> D0 (GPIO16)     MAX31865 SDI -> D7 (GPIO13)
    MAX31865 SDO -> D6 (GPIO12)     MAX31865 CLK -> D5 (GPIO14)
    MAX31865 VIN -> 3V3 (or 5V, depending on the module), GND -> GND.
  The module jumpers must match the number of wires of the probe
  (2/3/4 wires), and the same number must be given to begin().

  Register map used here (MAX31865 datasheet):
    0x00 configuration      0x01 RTD MSB        0x02 RTD LSB (+ fault bit)
    0x03/0x04 high fault threshold MSB/LSB
    0x05/0x06 low  fault threshold MSB/LSB
    0x07 fault status
  A register write is the register address with the top bit set (0x80).
*/

#ifndef MAX31865_PT100_H
#define MAX31865_PT100_H

#include <Arduino.h>
#include <stdint.h>
#include <math.h>

// Number of wires of the PT100 probe. These names intentionally match the
// ones used in the sketch configuration (PT100_WIRES), so switching to this
// driver changed nothing in the sketch settings.
enum Max31865Wires {
  MAX31865_2WIRE = 2,
  MAX31865_3WIRE = 3,
  MAX31865_4WIRE = 4
};

class Max31865Pt100 {
 public:
  // csPin: chip select, mosiPin: SDI on the module, misoPin: SDO on the
  // module, clkPin: CLK on the module.
  Max31865Pt100(uint8_t csPin, uint8_t mosiPin, uint8_t misoPin, uint8_t clkPin)
      : csPin_(csPin), mosiPin_(mosiPin), misoPin_(misoPin), clkPin_(clkPin),
        config_(0), lastRtdFaultBit_(false) {}

  // Sets up the pins and the chip. "wires" is MAX31865_2WIRE, _3WIRE or
  // _4WIRE and must match both the probe and the module jumpers.
  void begin(uint8_t wires) {
    pinMode(csPin_, OUTPUT);
    pinMode(mosiPin_, OUTPUT);
    pinMode(clkPin_, OUTPUT);
    pinMode(misoPin_, INPUT);
    digitalWrite(csPin_, HIGH);   // chip not selected
    digitalWrite(clkPin_, HIGH);  // SPI mode 3: clock idles high
    digitalWrite(mosiPin_, LOW);

    // Wide fault thresholds, far outside any plausible boiler temperature
    // (roughly -50 C and +250 C for a PT100 with RREF = 430 ohm). They are
    // not measurement limits: they only make a disconnected (open) or
    // shorted probe raise a fault instead of a believable temperature.
    // The threshold registers use the same format as the RTD data
    // registers: the 15-bit code sits in bits D15..D1, so the code must be
    // shifted left by one bit before writing. Without that shift the high
    // threshold landed near -8 C and every normal temperature raised the
    // 0x80 high-threshold fault (found December 23, 2026).
    writeRegister(REG_HIGH_FAULT_MSB, 0x73);  // code 0x39C6 << 1 = 0x738C
    writeRegister(REG_HIGH_FAULT_LSB, 0x8C);
    writeRegister(REG_LOW_FAULT_MSB, 0x2F);   // code 0x17E6 << 1 = 0x2FCC
    writeRegister(REG_LOW_FAULT_LSB, 0xCC);

    // Configuration register (datasheet bit meanings):
    //   bit 7 VBIAS on            bit 6 automatic conversion on
    //   bit 5 one-shot (unused)   bit 4 set only for a 3-wire probe
    //   bits 3-2 fault detection cycle (00 = none requested here)
    //   bit 1 fault status clear (written only by clearFault())
    //   bit 0 mains filter: 1 = 50 Hz rejection, 0 = 60 Hz
    config_ = CFG_VBIAS | CFG_AUTO_CONVERSION | CFG_FILTER_50HZ;
    if (wires == MAX31865_3WIRE) config_ |= CFG_3WIRE;
    writeRegister(REG_CONFIG, config_);

    // Let VBIAS settle and the first conversion finish (about 62.5 ms with
    // the 50 Hz filter) so the first reading is already meaningful.
    delay(100);
    clearFault();
  }

  // Selects the mains rejection filter: true = 50 Hz (Europe),
  // false = 60 Hz. Kept as a separate call because the sketch asks for it
  // explicitly right after begin().
  void enable50Hz(bool enable) {
    if (enable) config_ |= CFG_FILTER_50HZ;
    else        config_ &= (uint8_t)~CFG_FILTER_50HZ;
    writeRegister(REG_CONFIG, config_);
  }

  // Latest converted RTD value, 15 bits (0..32767). The resistance of the
  // probe is: R = readRTD() / 32768 * RREF. The fault bit that travels in
  // the LSB register is remembered for readFault().
  uint16_t readRTD() {
    uint8_t msb = readRegister(REG_RTD_MSB);
    uint8_t lsb = readRegister(REG_RTD_LSB);
    lastRtdFaultBit_ = (lsb & 0x01) != 0;
    return (uint16_t)(((uint16_t)msb << 8) | lsb) >> 1;
  }

  // Temperature in degrees Celsius. rNominal is the probe resistance at
  // 0 C (100 ohm for a PT100), rRef is the reference resistor on the module
  // (430 ohm on the PT100 version of the module).
  float temperature(float rNominal, float rRef) {
    float resistance = (float)readRTD() / 32768.0f * rRef;
    return resistanceToTemperature(resistance, rNominal);
  }

  // Fault status register (datasheet): bit 7 RTD above high threshold,
  // bit 6 RTD below low threshold, bit 5 REFIN- above 0.85 x VBIAS,
  // bit 4 REFIN- below 0.85 x VBIAS with FORCE- open, bit 3 RTDIN- below
  // 0.85 x VBIAS, bit 2 over/under-voltage. 0 means no fault.
  // If the RTD fault bit was set but the register reads 0 (can happen
  // before a fault detection cycle has run), 0x01 is returned so the
  // caller still treats the measurement as faulty.
  uint8_t readFault() {
    uint8_t fault = readRegister(REG_FAULT_STATUS);
    if (fault == 0 && lastRtdFaultBit_) fault = 0x01;
    return fault;
  }

  // Clears the fault status register. The clear bit is self-clearing in
  // the chip and is never kept in the shadow configuration.
  void clearFault() {
    writeRegister(REG_CONFIG, (uint8_t)(config_ | CFG_FAULT_CLEAR));
    lastRtdFaultBit_ = false;
  }

 private:
  // Register addresses.
  static const uint8_t REG_CONFIG         = 0x00;
  static const uint8_t REG_RTD_MSB        = 0x01;
  static const uint8_t REG_RTD_LSB        = 0x02;
  static const uint8_t REG_HIGH_FAULT_MSB = 0x03;
  static const uint8_t REG_HIGH_FAULT_LSB = 0x04;
  static const uint8_t REG_LOW_FAULT_MSB  = 0x05;
  static const uint8_t REG_LOW_FAULT_LSB  = 0x06;
  static const uint8_t REG_FAULT_STATUS   = 0x07;

  // Configuration register bits.
  static const uint8_t CFG_VBIAS           = 0x80;
  static const uint8_t CFG_AUTO_CONVERSION = 0x40;
  static const uint8_t CFG_3WIRE           = 0x10;
  static const uint8_t CFG_FAULT_CLEAR     = 0x02;
  static const uint8_t CFG_FILTER_50HZ     = 0x01;

  // Callendar-Van Dusen coefficients (IEC 60751) for a platinum probe:
  //   R(T) = R0 * (1 + A*T + B*T^2)                    for T >= 0
  //   R(T) = R0 * (1 + A*T + B*T^2 + C*(T-100)*T^3)    for T < 0
  static const float CVD_A;  //  3.9083e-3
  static const float CVD_B;  // -5.775e-7
  static const float CVD_C;  // -4.183e-12

  // Inverts the Callendar-Van Dusen equation. Above 0 C the quadratic
  // formula is exact; below 0 C a few Newton iterations on the full
  // equation (with the C term) refine the same starting estimate.
  static float resistanceToTemperature(float resistance, float rNominal) {
    float ratio = resistance / rNominal;
    float discriminant = CVD_A * CVD_A - 4.0f * CVD_B * (1.0f - ratio);
    if (discriminant < 0.0f) return NAN;  // impossible resistance
    float t = (-CVD_A + sqrtf(discriminant)) / (2.0f * CVD_B);
    if (t >= 0.0f) return t;
    for (int i = 0; i < 5; i++) {
      float r = rNominal * (1.0f + CVD_A * t + CVD_B * t * t +
                            CVD_C * (t - 100.0f) * t * t * t);
      float drdt = rNominal * (CVD_A + 2.0f * CVD_B * t +
                               CVD_C * (4.0f * t * t * t - 300.0f * t * t));
      if (drdt == 0.0f) break;
      t -= (r - resistance) / drdt;
    }
    return t;
  }

  // One SPI byte, mode 3 (clock idle high): MOSI is set while the clock is
  // low, the chip samples it on the rising edge, and MISO is read while it
  // is stable around that same edge. The 2 us half-periods keep the clock
  // near 250 kHz, far below the 5 MHz the chip allows.
  uint8_t transferByte(uint8_t out) {
    uint8_t in = 0;
    for (int bit = 7; bit >= 0; bit--) {
      digitalWrite(clkPin_, LOW);
      digitalWrite(mosiPin_, (out >> bit) & 0x01 ? HIGH : LOW);
      delayMicroseconds(2);
      digitalWrite(clkPin_, HIGH);
      if (digitalRead(misoPin_) == HIGH) in |= (uint8_t)(1u << bit);
      delayMicroseconds(2);
    }
    return in;
  }

  uint8_t readRegister(uint8_t address) {
    digitalWrite(csPin_, LOW);
    transferByte(address & 0x7F);        // top bit 0 = read
    uint8_t value = transferByte(0xFF);  // dummy byte, data comes back
    digitalWrite(csPin_, HIGH);
    return value;
  }

  void writeRegister(uint8_t address, uint8_t value) {
    digitalWrite(csPin_, LOW);
    transferByte((uint8_t)(address | 0x80));  // top bit 1 = write
    transferByte(value);
    digitalWrite(csPin_, HIGH);
  }

  uint8_t csPin_, mosiPin_, misoPin_, clkPin_;
  uint8_t config_;            // shadow of the configuration register
  bool lastRtdFaultBit_;      // fault bit seen by the last readRTD()
};

// Out-of-class definitions of the Callendar-Van Dusen coefficients.
const float Max31865Pt100::CVD_A = 3.9083e-3f;
const float Max31865Pt100::CVD_B = -5.775e-7f;
const float Max31865Pt100::CVD_C = -4.183e-12f;

#endif  // MAX31865_PT100_H
