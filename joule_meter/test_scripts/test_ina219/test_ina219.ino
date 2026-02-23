// test_ina219.ino
// Reads INA219 and prints bus voltage, shunt voltage, current, power every 500ms.
// Verifies sensor is wired correctly and returning sensible values.
// Wire: SDA=D2 (GPIO4), SCL=D1 (GPIO5), INA219 at 0x40

#include <Wire.h>
#include <Adafruit_INA219.h>

Adafruit_INA219 ina219;

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n\nINA219 Raw Reading Test");
  Serial.println("------------------------");

  if (!ina219.begin()) {
    Serial.println("ERROR: INA219 not found at 0x40. Check wiring and run i2c_scan first.");
    while (1) { delay(100); }
  }

  ina219.setCalibration_32V_2A();  // 32V bus max, 2A max, ~0.8mA resolution
  Serial.println("INA219 init OK — 32V/2A calibration");
  Serial.println();
  Serial.println("BusV(V)\tShuntV(mV)\tCurrent(mA)\tPower(mW)");
  Serial.println("-----------------------------------------------");
}

void loop() {
  float busVoltage_V   = ina219.getBusVoltage_V();
  float shuntVoltage_mV = ina219.getShuntVoltage_mV();
  float current_mA     = ina219.getCurrent_mA();
  float power_mW       = ina219.getPower_mW();

  Serial.print(busVoltage_V, 3);
  Serial.print("\t");
  Serial.print(shuntVoltage_mV, 2);
  Serial.print("\t\t");
  Serial.print(current_mA, 2);
  Serial.print("\t\t");
  Serial.println(power_mW, 2);

  delay(500);
}
