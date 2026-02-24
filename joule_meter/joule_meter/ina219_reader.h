// ina219_reader.h
// INA219Reader — non-blocking 400Hz sampler with energy integration.
// Wraps Adafruit INA219. Call update() from loop().

#pragma once

#include <Wire.h>
#include <Adafruit_INA219.h>

class INA219Reader {
public:
  INA219Reader() : _voltage_V(0), _current_A(0), _power_W(0),
                   _joules(0), _mAh(0), _lastSample_us(0), _startTime_ms(0) {
    _resetMinMax();
  }

  bool begin() {
    Wire.setClock(400000);  // 400kHz I2C — required for 400Hz sampling
    if (!_ina.begin()) return false;
    _ina.setCalibration_32V_2A();
    _lastSample_us = micros();
    _startTime_ms  = millis();
    return true;
  }

  // Call every loop iteration. Samples at 800Hz (every 1250µs).
  void update() {
    unsigned long now_us = micros();
    if (now_us - _lastSample_us < 1250) return;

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

    // Rolling min/max — reset each time the web client reads /data
    if (_voltage_V < _voltageMin) _voltageMin = _voltage_V;
    if (_voltage_V > _voltageMax) _voltageMax = _voltage_V;
    if (_current_A < _currentMin) _currentMin = _current_A;
    if (_current_A > _currentMax) _currentMax = _current_A;

    yield();  // Keep WiFi stack alive
  }

  void resetCounters() {
    _joules = 0;
    _mAh    = 0;
    _startTime_ms = millis();
  }

  // Called by web server after each /data read to start a fresh window
  void resetMinMax() { _resetMinMax(); }

  float getVoltage()    const { return _voltage_V; }
  float getCurrent()    const { return _current_A; }
  float getPower()      const { return _power_W; }
  float getJoules()     const { return _joules; }
  float getWh()         const { return _joules / 3600.0f; }
  float getMah()        const { return _mAh; }
  float getVoltageMin() const { return _voltageMin > 1e8f ? _voltage_V : _voltageMin; }
  float getVoltageMax() const { return _voltageMax < -1e8f ? _voltage_V : _voltageMax; }
  float getCurrentMin() const { return _currentMin > 1e8f ? _current_A : _currentMin; }
  float getCurrentMax() const { return _currentMax < -1e8f ? _current_A : _currentMax; }

  unsigned long getUptime() const {
    return (millis() - _startTime_ms) / 1000UL;
  }

private:
  void _resetMinMax() {
    _voltageMin =  1e9f;  _voltageMax = -1e9f;
    _currentMin =  1e9f;  _currentMax = -1e9f;
  }

  Adafruit_INA219 _ina;
  float           _voltage_V;
  float           _current_A;
  float           _power_W;
  float           _joules;
  float           _mAh;
  float           _voltageMin, _voltageMax;
  float           _currentMin, _currentMax;
  unsigned long   _lastSample_us;
  unsigned long   _startTime_ms;
};
