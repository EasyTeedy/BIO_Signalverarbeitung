/* Lab1Code1 modifiziert (Aufgabe 5 und 6)
   Messbereich +-8 g, ODR 100 Hz (ACC_CONFIG1, Datenblatt S. 64).
   Ausgabe: X, Y, Z (Rohwerte, 256 LSB/g) und millis() als Zeitstempel.
*/

#include <Wire.h>
#include "SparkFun_BMA400_Arduino_Library.h"

#define BMA400_STATUS_REG 0x03
#define BMA400_ACCEL_DATA_REG 0x04

BMA400 accel;

int16_t readRawAxis(uint8_t lsb, uint8_t msb) {
  int16_t value = ((uint16_t)msb << 8) | lsb;
  if (value > 2047) {
    value -= 4096;
  }
  return value;
}

// drdy_stat (Bit 7 im STATUS-Register, Datenblatt S. 51)
bool dataReady() {
  Wire.beginTransmission(BMA400_I2C_ADDRESS_DEFAULT);
  Wire.write(BMA400_STATUS_REG);
  if (Wire.endTransmission(false) != 0) {
    return false;
  }
  if (Wire.requestFrom((uint8_t)BMA400_I2C_ADDRESS_DEFAULT, (uint8_t)1) != 1) {
    return false;
  }
  return Wire.read() & 0x80;
}

void setup() {
  Serial.begin(57600);
  Wire.begin();

  if (accel.beginI2C() != BMA400_OK) {
    Serial.println("Not Connected. Please check connections and read the hookup guide.");
    while (1);
  }

  accel.setRange(BMA400_RANGE_8G);
  accel.setODR(BMA400_ODR_100HZ);
}

void loop() {
  // nur neue Werte ausgeben -> keine doppelten Messpunkte
  if (!dataReady()) {
    return;
  }

  Wire.beginTransmission(BMA400_I2C_ADDRESS_DEFAULT);
  Wire.write(BMA400_ACCEL_DATA_REG);
  if (Wire.endTransmission(false) != 0) {
    return;
  }

  if (Wire.requestFrom((uint8_t)BMA400_I2C_ADDRESS_DEFAULT, (uint8_t)6) == 6) {
    uint8_t xLsb = Wire.read();
    uint8_t xMsb = Wire.read();
    uint8_t yLsb = Wire.read();
    uint8_t yMsb = Wire.read();
    uint8_t zLsb = Wire.read();
    uint8_t zMsb = Wire.read();

    Serial.print(readRawAxis(xLsb, xMsb));
    Serial.print("\t");
    Serial.print(readRawAxis(yLsb, yMsb));
    Serial.print("\t");
    Serial.print(readRawAxis(zLsb, zMsb));
    Serial.print("\t");
    Serial.println(millis());
  }
}
