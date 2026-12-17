#include <Wire.h>
#include <string.h>  // for memcpy

#define ADS1015_ADDRESS 0x48
#define REG_CONVERSION 0x00
#define REG_CONFIG     0x01

void setup() {
  Wire.begin();
  Wire.setClock(400000);
  Serial.begin(1000000);

  // CONFIG REGISTER layout:
  // Bit15   : OS = don't care in continuous mode
  // Bits14-12: MUX = 100 for AIN0-GND
  // Bits11-9 : PGA = 001 for ±4.096V
  // Bit8    : MODE = 0 for continuous
  // Bits7-5 : DR = 111 for 3300 SPS
  // Bits4-0 : comparator disabled

  uint16_t config =
      (4 << 12) |   // MUX = AIN0-GND
      (2 << 9)  |   // Gain = ±2.096V
      (0 << 8)  |   // Continuous mode
      (7 << 5)  |   // 3300 SPS
      0x03;         // Comparator disabled

  Wire.beginTransmission(ADS1015_ADDRESS);
  Wire.write(REG_CONFIG);
  Wire.write(config >> 8);
  Wire.write(config & 0xFF);
  Wire.endTransmission();

  // Point the register pointer at the conversion register ONCE.
  // As long as we only read afterwards (no further register writes),
  // the ADS1015 keeps returning the conversion register on every
  // Wire.requestFrom() call, so this doesn't need to be repeated in loop().
  Wire.beginTransmission(ADS1015_ADDRESS);
  Wire.write(REG_CONVERSION);
  Wire.endTransmission();
}

void loop() {
  Wire.requestFrom(ADS1015_ADDRESS, 2);
  if (Wire.available() == 2) {
    uint16_t raw = (Wire.read() << 8) | Wire.read();
    raw >>= 4;  // ADS1015 left-aligns 12-bit results
    uint32_t timestamp_us = micros();  // Zeitstempel direkt nach dem Auslesen

    // Fixed-width binary packet: 1 sync byte + 4 byte timestamp + 2 byte
    // value + 1 checksum byte. The checksum lets the PC side detect a
    // false sync lock (e.g. if 0xAA happens to occur naturally inside a
    // timestamp or ADC value) and re-synchronize instead of silently
    // decoding garbage as if it were a valid sample.
    uint8_t packet[8];
    packet[0] = 0xAA;                                   // sync byte
    memcpy(&packet[1], &timestamp_us, sizeof(timestamp_us));  // 4 bytes, little-endian
    memcpy(&packet[5], &raw, sizeof(raw));                     // 2 bytes, little-endian
    packet[7] = packet[1] ^ packet[2] ^ packet[3] ^ packet[4] ^ packet[5] ^ packet[6];  // XOR checksum of payload

    Serial.write(packet, sizeof(packet));
  }
}
