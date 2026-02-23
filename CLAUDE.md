# ESP8266 Joule Meter — CLAUDE.md

## Project Overview

A WiFi-connected energy meter using an INA219 current/voltage sensor and ESP8266.
The device measures voltage, current, power and integrates energy over time (joules, Wh, mAh).
Data is served via a web interface hosted on the ESP8266 itself.

```
┌──────────────┐    I2C     ┌─────────┐    in-line    ┌──────────┐
│   ESP8266    │ ─────────► │ INA219  │ ─────────────  │  Load    │
│  NodeMCU     │            │ sensor  │    shunt       │ (device  │
│  Amica       │            └─────────┘   resistor     │  under   │
│              │  WiFi                                  │  test)   │
│  Web server  │ ──────────► Browser                   └──────────┘
└──────────────┘
```

---

## Hardware

### ESP8266 NodeMCU Amica

| Property | Value |
|----------|-------|
| MCU | ESP8266EX |
| Flash | 4MB |
| Logic voltage | 3.3V — DO NOT apply 5V to any GPIO |
| USB chip | CP2102 — supports auto-reset (no manual IO0 jumper needed) |
| FQBN | `esp8266:esp8266:nodemcuv2` |
| Core | `esp8266:esp8266` |

**Key differences from ESP32:**
- Single core — WiFi and application share the same CPU
- No PSRAM, ~80KB heap available to sketch
- No FreeRTOS multicore — call `yield()` or `delay()` regularly to keep WiFi alive
- Auto-reset via RTS/DTR — just run upload, no jumper wiring

### INA219 Sensor

| Property | Value |
|----------|-------|
| Interface | I2C |
| Default address | 0x40 (A0=A1=GND) |
| Bus voltage range | 0–26V |
| Max current (default 0.1Ω shunt) | ±3.2A |
| Resolution | ~1mA / ~4mV |
| Library | Adafruit INA219 |

### Wiring

```
NodeMCU         INA219
─────────────────────────────
3.3V    ──────► VCC
GND     ──────► GND
D2 (GPIO4) ───► SDA
D1 (GPIO5) ───► SCL

INA219 in-line wiring:
VIN+  ──── positive rail of power source
VIN-  ──── positive terminal of load
Load negative ──── power source negative (shared GND)
```

**Important:** ESP8266 GND, INA219 GND, and load GND must all be shared.

---

## Development Environment

### Toolchain

Same machine as ESP32CamCYD project:

```
arduino-cli:
  C:/Users/X1/AppData/Local/Programs/Arduino IDE/resources/app/lib/backend/resources/arduino-cli.exe

Python venv (pyserial etc.):
  C:/Users/X1/Documents/AI tests/<project-folder>/venv
  Always activate before running Python tools.

ESP8266 core:  esp8266:esp8266
FQBN:          esp8266:esp8266:nodemcuv2
```

### First-Time Setup (ESP8266 core)

```bash
# Add ESP8266 board manager URL
arduino-cli config add board_manager.additional_urls \
  https://arduino.esp8266.com/stable/package_esp8266com_index.json

# Install ESP8266 core
arduino-cli core update-index
arduino-cli core install esp8266:esp8266

# Install required libraries
arduino-cli lib install "Adafruit INA219"
arduino-cli lib install "Adafruit BusIO"
arduino-cli lib install "ArduinoJson"
```

### Compile & Flash

```bash
# Compile
arduino-cli compile --fqbn esp8266:esp8266:nodemcuv2 ./joule_meter

# Flash (auto-reset — no jumper needed)
arduino-cli upload -p COM_PORT --fqbn esp8266:esp8266:nodemcuv2 ./joule_meter

# Monitor
# arduino-cli monitor is non-interactive in Claude Code — use Python instead:
venv/Scripts/python serial_monitor.py COM_PORT 115200
```

**Find the COM port:**
```bash
arduino-cli board list
```
Or check Windows Device Manager → Ports → "Silicon Labs CP210x" — note the COM number.

---

## Serial Ports

| Device | Port | Chip |
|--------|------|------|
| ESP32-CAM | COM11 | CP2102 |
| CYD | COM12 | CP2105 |
| **ESP8266 NodeMCU** | **TBD — check Device Manager** | CP2102 |

---

## Project Structure

```
joule_meter/
├── CLAUDE.md                  # This file
├── joule_meter/
│   ├── joule_meter.ino        # Main sketch
│   ├── ina219_reader.h        # INA219 read + integration logic
│   └── web_server.h           # HTTP endpoints + HTML page
└── test_scripts/
    ├── test_i2c_scan.ino      # Scan I2C bus, confirm INA219 at 0x40
    └── test_ina219.ino        # Print raw readings to serial
```

---

## Architecture

### Measurement Loop

```
loop():
  every 100ms:
    read INA219 → voltage_V, current_A, power_W
    dt = millis() - lastSample
    joules  += power_W  * (dt / 1000.0)
    mAh     += current_A * (dt / 3600.0) * 1000.0
    lastSample = millis()
    yield()   ← CRITICAL on ESP8266 — keeps WiFi alive

  handle web server requests (server.handleClient())
```

### Web Interface Endpoints

| Endpoint | Returns |
|----------|---------|
| `GET /` | HTML dashboard (auto-refresh every 2s) |
| `GET /data` | JSON: voltage, current, power, joules, Wh, mAh, uptime |
| `POST /reset` | Reset energy counters to zero |

### WiFi Setup

Use `WiFiManager` library or hardcode SSID/password. For first version, hardcode:
```cpp
const char* WIFI_SSID = "your_ssid";
const char* WIFI_PASS = "your_password";
```

---

## INA219 Calibration Notes

The default Adafruit INA219 library is calibrated for 32V / 2A range.
For general-purpose use, call:
```cpp
ina219.setCalibration_32V_2A();   // 32V bus, 2A max, 0.8mA resolution
// or for higher current:
ina219.setCalibration_32V_1A();   // finer resolution at lower current
```

To measure beyond 3.2A you need a lower-value external shunt resistor and custom calibration.

---

## Known ESP8266 Gotchas

| Issue | Solution |
|-------|----------|
| WiFi drops / WDT reset | Call `yield()` or `delay(1)` in every tight loop |
| `delay()` blocks WiFi | Use non-blocking millis() timing instead |
| 3.3V only | Never connect 5V signals to GPIO — no 5V tolerance |
| I2C SDA/SCL | Always D2/D1 (GPIO4/GPIO5) — hardwired in Wire library default |
| Flash mode | Auto-reset via CP2102 RTS/DTR — no manual IO0 jumper |
| Heap fragmentation | Avoid String class in loops — use char[] or static buffers |
| No hardware I2C | ESP8266 uses bit-bang I2C — keep wires short (<20cm) |

---

## Debugging Workflow

1. **I2C scan first** — run `test_i2c_scan.ino`, confirm `0x40` appears
2. **Raw readings** — run `test_ina219.ino`, verify voltage/current make sense
3. **WiFi + web server** — connect phone to same network, open `http://<IP>/data`
4. **Integration** — verify joule counter increments correctly under known load

---

## Useful References

- [ESP8266 Arduino Core Docs](https://arduino-esp8266.readthedocs.io/)
- [Adafruit INA219 Library](https://github.com/adafruit/Adafruit_INA219)
- [INA219 Datasheet](https://www.ti.com/lit/ds/symlink/ina219.pdf)
- [NodeMCU Amica Pinout](https://components101.com/development-boards/nodemcu-esp8266-pinout-features-and-datasheet)

---

*Created: February 2026*
