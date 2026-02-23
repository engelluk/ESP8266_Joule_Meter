// joule_meter.ino
// ESP8266 WiFi energy meter — INA219 + WiFiManager + web dashboard.
//
// First boot: ESP creates "JouleMeter-AP" hotspot.
// Connect to it, enter your WiFi credentials in the captive portal.
// ESP reboots and prints its IP to Serial. Open http://<IP>/ in browser.
//
// Serial: 115200 baud

#include <WiFiManager.h>
#include "ina219_reader.h"
#include "web_server.h"

INA219Reader       ina219;
JouleMeterWebServer webServer;

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n\nJoule Meter — ESP8266");
  Serial.println("======================");

  // --- INA219 ---
  if (!ina219.begin()) {
    Serial.println("ERROR: INA219 not found. Check wiring (SDA=D2, SCL=D1).");
    // Halt — nothing useful to do without the sensor
    while (true) { delay(1000); }
  }
  Serial.println("INA219 OK");

  // --- WiFi (captive portal on first boot) ---
  WiFiManager wm;
  // Uncomment to reset saved credentials during development:
  // wm.resetSettings();
  Serial.println("Connecting to WiFi...");
  if (!wm.autoConnect("JouleMeter-AP")) {
    Serial.println("WiFi connect failed — rebooting in 5s");
    delay(5000);
    ESP.restart();
  }
  Serial.print("WiFi connected — IP: ");
  Serial.println(WiFi.localIP());

  // --- Web server ---
  webServer.begin(ina219);
  Serial.println("Web server started. Open http://" + WiFi.localIP().toString() + "/");
}

void loop() {
  ina219.update(millis());
  webServer.handleClient();
  yield();
}
