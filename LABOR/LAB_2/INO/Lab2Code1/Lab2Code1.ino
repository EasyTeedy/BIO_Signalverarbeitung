
#include <SparkFun_ADS1015_Arduino_Library.h> //Bibliothek unter folgendem Link verfügbar:  http://librarymanager/All#SparkFun_ADS1015

#include <Wire.h>
#include "SparkFun_Qwiic_OpenLog_Arduino_Library.h" // OpenLog library

const int sampleRateHz = 700;
unsigned long lastMicros = 0;

void setup() {
  Serial.begin(1000000); // High baud rate
}

void loop() {
  unsigned long now = micros();
  if (1) {
    uint16_t val = (uint16_t) analogRead(A0);
    unsigned long timestamp_us = micros();

    uint8_t packet[8];
    packet[0] = 0xAA;                                          // sync byte
    memcpy(&packet[1], &timestamp_us, sizeof(timestamp_us));   // 4 bytes, little-endian
    memcpy(&packet[5], &val, sizeof(val));                      // 2 bytes, little-endian
    packet[7] = packet[1] ^ packet[2] ^ packet[3] ^ packet[4] ^ packet[5] ^ packet[6];  // XOR checksum of payload

    Serial.write(packet, sizeof(packet));
    
  }
}
