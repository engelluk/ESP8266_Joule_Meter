// test_i2c_scan.ino
// Scans all I2C addresses and prints found devices to Serial.
// Expect INA219 at 0x40.
// Wire: SDA=D2 (GPIO4), SCL=D1 (GPIO5)

#include <Wire.h>

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n\nI2C Scanner — ESP8266");
  Serial.println("SDA=D2 (GPIO4)  SCL=D1 (GPIO5)");
  Serial.println("-------------------------------");
  Wire.begin();  // default: SDA=GPIO4, SCL=GPIO5
}

void loop() {
  int found = 0;

  Serial.println("Scanning...");
  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    byte err = Wire.endTransmission();
    if (err == 0) {
      Serial.print("  Found device at 0x");
      if (addr < 16) Serial.print("0");
      Serial.print(addr, HEX);
      if (addr == 0x40) Serial.print("  <-- INA219");
      Serial.println();
      found++;
    } else if (err == 4) {
      Serial.print("  Unknown error at 0x");
      if (addr < 16) Serial.print("0");
      Serial.println(addr, HEX);
    }
  }

  if (found == 0) {
    Serial.println("  No devices found. Check wiring.");
  } else {
    Serial.print("  Total devices found: ");
    Serial.println(found);
  }

  Serial.println();
  delay(3000);
}
