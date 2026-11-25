/*
  Check that the BMA400 and Qwiic OpenLog work together on the I2C bus.
  Serial Monitor: 57600 baud.
*/

#include <Wire.h>
#include "SparkFun_BMA400_Arduino_Library.h"
#include "SparkFun_Qwiic_OpenLog_Arduino_Library.h"

#define BMA400_ACCEL_DATA_REG 0x04

const uint8_t OPENLOG_ADDRESS = 42;
const char TEST_FILENAME[] = "BMA_test.txt";

BMA400 accel;
OpenLog myLog;

int16_t readRawAxis(uint8_t lsb, uint8_t msb)
{
  int16_t value = ((uint16_t)msb << 8) | lsb;
  if (value > 2047)
    value -= 4096;
  return value;
}

void scanI2C()
{
  bool foundDevice = false;
  for (uint8_t address = 1; address < 127; address++)
  {
    Wire.beginTransmission(address);
    if (Wire.endTransmission() == 0)
    {
      Serial.print(F("I2C device found at 0x"));
      if (address < 16)
        Serial.print('0');
      Serial.println(address, HEX);
      foundDevice = true;
    }
  }

  if (!foundDevice)
    Serial.println(F("No I2C devices found."));
}

void setup()
{
  Serial.begin(57600);
  Wire.begin();
  delay(500);

  Serial.println(F("Scanning I2C bus; expected BMA400=0x14 and OpenLog=0x2A:"));
  scanI2C();

  if (accel.beginI2C() != BMA400_OK)
  {
    Serial.println(F("BMA400 initialization failed. Check whether address 0x14 appeared above."));
    while (1)
      delay(1000);
  }

  accel.setRange(BMA400_RANGE_8G);
  accel.setODR(BMA400_ODR_200HZ);
  Serial.println(F("BMA400 initialized."));

  Wire.beginTransmission(OPENLOG_ADDRESS);
  if (Wire.endTransmission() != 0)
  {
    Serial.println(F("OpenLog not found at I2C address 0x2A."));
    while (1)
      delay(1000);
  }

  if (!myLog.begin(OPENLOG_ADDRESS))
  {
    Serial.println(F("OpenLog found, but the SD card did not initialize."));
    while (1)
      delay(1000);
  }

  if (!myLog.append(TEST_FILENAME))
  {
    Serial.println(F("Could not open BMA_test.txt on the SD card."));
    while (1)
      delay(1000);
  }

  myLog.println(F("X_g\tY_g\tZ_g\tTime_us"));

  for (uint8_t sample = 0; sample < 10; sample++)
  {
    Wire.beginTransmission(BMA400_I2C_ADDRESS_DEFAULT);
    Wire.write(BMA400_ACCEL_DATA_REG);
    if (Wire.endTransmission(false) != 0 ||
        Wire.requestFrom((uint8_t)BMA400_I2C_ADDRESS_DEFAULT, (uint8_t)6) != 6)
    {
      Serial.println(F("BMA400 data read failed."));
      break;
    }

    uint8_t xLsb = Wire.read();
    uint8_t xMsb = Wire.read();
    uint8_t yLsb = Wire.read();
    uint8_t yMsb = Wire.read();
    uint8_t zLsb = Wire.read();
    uint8_t zMsb = Wire.read();
    uint32_t timestampUs = micros();

    float x = readRawAxis(xLsb, xMsb) / 256.0;
    float y = readRawAxis(yLsb, yMsb) / 256.0;
    float z = readRawAxis(zLsb, zMsb) / 256.0;

    Serial.print(x, 2);
    Serial.print('\t');
    Serial.print(y, 2);
    Serial.print('\t');
    Serial.print(z, 2);
    Serial.print('\t');
    Serial.println(timestampUs);

    myLog.print(x);
    myLog.print('\t');
    myLog.print(y);
    myLog.print('\t');
    myLog.print(z);
    myLog.print('\t');
    myLog.println(timestampUs);
    delay(5);
  }

  if (!myLog.syncFile())
  {
    Serial.println(F("Test data could not be synchronized to the SD card."));
    while (1)
      delay(1000);
  }

  Serial.println(F("Test complete. Check BMA_test.txt on the SD card."));
  Serial.println(F("Power off before removing the SD card."));
}

void loop()
{
}
