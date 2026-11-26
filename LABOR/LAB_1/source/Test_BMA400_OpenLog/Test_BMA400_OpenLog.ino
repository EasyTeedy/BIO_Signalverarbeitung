/*
  Record a 10-second BMA400 capture to the Qwiic OpenLog.
  Serial Monitor: 57600 baud.
*/

#include <Wire.h>
#include "SparkFun_BMA400_Arduino_Library.h"
#include "SparkFun_Qwiic_OpenLog_Arduino_Library.h"

#define BMA400_ACCEL_DATA_REG 0x04

const uint8_t OPENLOG_ADDRESS = 42;
const char TASK9_FILENAME[] = "TASK9BMA.TXT";
const uint32_t RECORD_DURATION_MS = 10000UL;

BMA400 accel;
OpenLog myLog;

int16_t readRawAxis(uint8_t lsb, uint8_t msb)
{
  int16_t value = ((uint16_t)msb << 8) | lsb;
  if (value > 2047)
    value -= 4096;
  return value;
}

bool readAcceleration(float &x, float &y, float &z)
{
  Wire.beginTransmission(BMA400_I2C_ADDRESS_DEFAULT);
  Wire.write(BMA400_ACCEL_DATA_REG);
  if (Wire.endTransmission(false) != 0)
    return false;

  if (Wire.requestFrom((uint8_t)BMA400_I2C_ADDRESS_DEFAULT, (uint8_t)6) != 6)
  {
    while (Wire.available())
      Wire.read();
    return false;
  }

  uint8_t xLsb = Wire.read();
  uint8_t xMsb = Wire.read();
  uint8_t yLsb = Wire.read();
  uint8_t yMsb = Wire.read();
  uint8_t zLsb = Wire.read();
  uint8_t zMsb = Wire.read();

  x = readRawAxis(xLsb, xMsb) / 256.0;
  y = readRawAxis(yLsb, yMsb) / 256.0;
  z = readRawAxis(zLsb, zMsb) / 256.0;
  return true;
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
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);

  Serial.begin(57600);
  Wire.begin();
  Wire.setClock(100000);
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

  Serial.println(F("If TASK9BMA.TXT already exists, rename or remove it first."));
  if (!myLog.append(TASK9_FILENAME))
  {
    Serial.println(F("Could not open TASK9BMA.TXT on the SD card."));
    while (1)
      delay(1000);
  }

  Serial.println(F("Recording for 10 seconds..."));
  digitalWrite(LED_BUILTIN, HIGH);
  const uint32_t startTimeMs = millis();
  uint32_t samplesWritten = 0;
  uint32_t readErrors = 0;

  while ((uint32_t)(millis() - startTimeMs) < RECORD_DURATION_MS)
  {
    float x;
    float y;
    float z;
    if (!readAcceleration(x, y, z))
    {
      readErrors++;
      continue;
    }

    const uint32_t sampleTimeMs = millis();

    myLog.print(x, 2);
    myLog.print('\t');
    myLog.print(y, 2);
    myLog.print('\t');
    myLog.print(z, 2);
    myLog.print('\t');
    myLog.println(sampleTimeMs);
    samplesWritten++;
  }

  if (!myLog.syncFile())
  {
    Serial.println(F("Recording finished, but data could not be synchronized to the SD card."));
    while (1)
      delay(1000);
  }

  Serial.print(F("Recording complete. Samples written: "));
  Serial.println(samplesWritten);
  Serial.print(F("BMA400 read errors: "));
  Serial.println(readErrors);
  Serial.println(F("TASK9BMA.TXT synchronized successfully."));
  Serial.println(F("Power off before removing the SD card."));
}

void loop()
{
  digitalWrite(LED_BUILTIN, HIGH);
  delay(500);
  digitalWrite(LED_BUILTIN, LOW);
  delay(500);
}
