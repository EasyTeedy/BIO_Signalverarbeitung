void setup() {
  Serial.begin(1000000); // hohe Baudrate
}

void loop() {
  uint16_t val = (uint16_t) analogRead(A0);
  unsigned long timestamp_us = micros();

  uint8_t packet[8];
  packet[0] = 0xAA;                                          // Synchronisationsbyte
  memcpy(&packet[1], &timestamp_us, sizeof(timestamp_us));   // 4 Byte, Little-Endian
  memcpy(&packet[5], &val, sizeof(val));                     // 2 Byte, Little-Endian
  packet[7] = packet[1] ^ packet[2] ^ packet[3] ^ packet[4] ^ packet[5] ^ packet[6];  // XOR-Prüfsumme

  Serial.write(packet, sizeof(packet));
}
