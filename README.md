# ESP8266 Joule Meter

A WiFi-connected energy meter based on an ESP8266 NodeMCU and an INA219 current/voltage sensor.
Measures voltage, current, and power in real time and integrates energy (J, Wh) and charge (mAh) over time.
All data is served via a web dashboard hosted on the ESP8266 itself — no cloud, no app required.

![Dashboard showing live voltage, current, power, energy cards and a power-over-time graph](docs/dashboard.png)

---

## Features

- **Live readings** — voltage (V), current (mA), power (W) at 10 Hz
- **Energy integration** — joules, Wh, mAh accumulated since last reset
- **Power graph** — rolling 4-minute canvas graph, auto-scaling Y axis
- **Web dashboard** — served directly from the ESP8266, works in any browser
- **WiFi setup** — captive portal on first boot (no hardcoded credentials)
- **Reset button** — zero the energy counters without rebooting

---

## Hardware

| Part | Details |
|------|---------|
| MCU | ESP8266 NodeMCU Amica (ESP8266EX, 4MB flash) |
| Sensor | INA219 breakout (I2C, default address 0x40) |
| Interface | Any browser on the same WiFi network |

### Wiring

```
NodeMCU         INA219
──────────────────────────
3.3V    ──────► VCC
GND     ──────► GND
D2 (GPIO4) ───► SDA
D1 (GPIO5) ───► SCL

INA219 in-line:
VIN+  ── positive rail of power source
VIN-  ── positive terminal of load
Load GND ── shared with power source GND and NodeMCU GND
```

---

## Project Structure

```
joule_meter/
├── joule_meter/
│   ├── joule_meter.ino      # Main sketch — WiFi setup, main loop
│   ├── ina219_reader.h      # INA219 sampling and energy integration
│   └── web_server.h         # HTTP endpoints and HTML dashboard
└── test_scripts/
    ├── test_i2c_scan/
    │   └── test_i2c_scan.ino    # Scan I2C bus, confirm INA219 at 0x40
    └── test_ina219/
        └── test_ina219.ino      # Print raw V/mA/mW readings to serial
serial_monitor.py                # Simple pyserial monitor script
```

---

## Getting Started

### 1. Install dependencies

```bash
# Add ESP8266 board manager and install core
arduino-cli config add board_manager.additional_urls \
  https://arduino.esp8266.com/stable/package_esp8266com_index.json
arduino-cli core update-index
arduino-cli core install esp8266:esp8266

# Install libraries
arduino-cli lib install "Adafruit INA219"
arduino-cli lib install "Adafruit BusIO"
arduino-cli lib install "WiFiManager@0.16.0"
```

> **Note:** Use WiFiManager **0.16.0** specifically. Version 2.x has a known captive portal bug with ESP8266 core 2.7.x.

### 2. (Optional) Verify hardware with test scripts

```bash
ACLI="<path-to-arduino-cli>"
FQBN="esp8266:esp8266:nodemcuv2"
PORT="COM11"   # adjust to your port

# Step 1 — confirm INA219 is found at 0x40
"$ACLI" compile --fqbn $FQBN ./joule_meter/test_scripts/test_i2c_scan
"$ACLI" upload  -p $PORT --fqbn $FQBN ./joule_meter/test_scripts/test_i2c_scan

# Step 2 — verify raw readings with a known load
"$ACLI" compile --fqbn $FQBN ./joule_meter/test_scripts/test_ina219
"$ACLI" upload  -p $PORT --fqbn $FQBN ./joule_meter/test_scripts/test_ina219
```

Monitor serial output (115200 baud):
```bash
python -m venv venv && venv/Scripts/pip install pyserial
venv/Scripts/python -u serial_monitor.py $PORT 115200
```

### 3. Flash the main sketch

```bash
"$ACLI" compile --fqbn $FQBN ./joule_meter/joule_meter
"$ACLI" upload  -p $PORT --fqbn $FQBN ./joule_meter/joule_meter
```

### 4. Connect to WiFi

On first boot the ESP creates a hotspot called **`JouleMeter-AP`**.

1. Connect your phone or PC to `JouleMeter-AP`
2. A captive portal page should open automatically, or navigate to `http://192.168.4.1`
3. Select your home WiFi network and enter the password
4. The ESP reboots, connects, and prints its IP to serial

Open `http://<IP>/` in any browser on the same network.

---

## Web API

| Endpoint | Method | Description |
|----------|--------|-------------|
| `/` | GET | HTML dashboard |
| `/data` | GET | JSON snapshot of all readings |
| `/reset` | POST | Zero energy and charge counters |

### `/data` response

```json
{
  "v": 5.012,
  "i": 0.1234,
  "p": 0.6185,
  "j": 123.45,
  "wh": 0.03429,
  "mah": 6.852,
  "uptime": 200
}
```

| Field | Unit |
|-------|------|
| `v` | Volts |
| `i` | Amps |
| `p` | Watts |
| `j` | Joules |
| `wh` | Watt-hours |
| `mah` | Milliamp-hours |
| `uptime` | Seconds since last counter reset |

---

## Measurement Details

- **Sample rate:** 10 Hz (every 100ms)
- **Integration:** uses actual elapsed time `dt` per sample — accurate even under WiFi jitter
- **Calibration:** `setCalibration_32V_2A()` — 32V max bus voltage, 2A max current, ~0.8mA resolution
- **Graph:** 120 samples rolling window (4 minutes at 2s display interval), rendered client-side on a Canvas element

---

## Limitations

- Max measurable current: ~3.2A with the default 0.1Ω shunt resistor on most INA219 breakouts
- Max bus voltage: 26V
- Energy counters reset on power cycle (no persistent storage)
- Graph history is lost on page reload (stored in browser memory only)
