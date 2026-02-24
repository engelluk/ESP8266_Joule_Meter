// ina219_reader.h
// INA219Reader — non-blocking 400Hz sampler with energy integration.
// Wraps Adafruit INA219. Call update() from loop().

#pragma once

#include <Wire.h>
#include <Adafruit_INA219.h>

class INA219Reader {
public:
  INA219Reader() : _voltage_V(0), _current_A(0), _power_W(0),
                   _joules(0), _mAh(0), _lastSample_us(0), _startTime_ms(0) {}

  bool begin() {
    Wire.setClock(400000);  // 400kHz I2C — required for 400Hz sampling
    if (!_ina.begin()) return false;
    _ina.setCalibration_32V_2A();
    _lastSample_us = micros();
    _startTime_ms  = millis();
    return true;
  }

  // Call every loop iteration. Samples at 400Hz (every 2500µs).
  void update() {
    unsigned long now_us = micros();
    if (now_us - _lastSample_us < 2500) return;

    float dt_s = (now_us - _lastSample_us) / 1000000.0f;
    _lastSample_us = now_us;

    _voltage_V = _ina.getBusVoltage_V();
    _current_A = _ina.getCurrent_mA() / 1000.0f;
    _power_W   = _ina.getPower_mW()   / 1000.0f;

    // Guard against negative current (sensor noise at idle)
    if (_current_A < 0) _current_A = 0;
    if (_power_W   < 0) _power_W   = 0;

    _joules += _power_W   * dt_s;
    _mAh    += _current_A * (dt_s / 3.6f);  // A * s / 3600 * 1000 = mAh

    yield();  // Keep WiFi stack alive
  }

  void resetCounters() {
    _joules = 0;
    _mAh    = 0;
    _startTime_ms = millis();
  }

  float getVoltage() const { return _voltage_V; }
  float getCurrent() const { return _current_A; }
  float getPower()   const { return _power_W; }
  float getJoules()  const { return _joules; }
  float getWh()      const { return _joules / 3600.0f; }
  float getMah()     const { return _mAh; }

  // Uptime in seconds since last reset
  unsigned long getUptime() const {
    return (millis() - _startTime_ms) / 1000UL;
  }

private:
  Adafruit_INA219 _ina;
  float           _voltage_V;
  float           _current_A;
  float           _power_W;
  float           _joules;
  float           _mAh;
  unsigned long   _lastSample_us;
  unsigned long   _startTime_ms;
};
