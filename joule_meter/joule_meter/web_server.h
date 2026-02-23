// web_server.h
// JouleMeterWebServer — HTTP endpoints + HTML dashboard.
// Wraps ESP8266WebServer on port 80.

#pragma once

#include <ESP8266WebServer.h>
#include "ina219_reader.h"

// ---------------------------------------------------------------------------
// Dashboard HTML (stored in flash — PROGMEM — to spare heap)
// ---------------------------------------------------------------------------
static const char DASHBOARD_HTML[] PROGMEM = R"rawhtml(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Joule Meter</title>
<style>
  body{font-family:sans-serif;background:#1a1a2e;color:#eee;margin:0;padding:20px;}
  h1{color:#e94560;margin-bottom:4px;}
  .sub{color:#888;font-size:.85em;margin-bottom:24px;}
  .grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(140px,1fr));gap:12px;}
  .card{background:#16213e;border-radius:8px;padding:16px;text-align:center;}
  .label{font-size:.75em;color:#888;text-transform:uppercase;letter-spacing:.05em;}
  .value{font-size:1.8em;font-weight:bold;color:#e94560;margin:6px 0 2px;}
  .unit{font-size:.8em;color:#aaa;}
  .btn{display:block;margin:24px auto 0;padding:10px 32px;background:#e94560;
       color:#fff;border:none;border-radius:6px;font-size:1em;cursor:pointer;}
  .btn:hover{background:#c73652;}
  #status{text-align:center;color:#888;font-size:.8em;margin-top:12px;}
</style>
</head>
<body>
<h1>Joule Meter</h1>
<p class="sub">ESP8266 + INA219 &mdash; updates every 2s</p>
<div class="grid">
  <div class="card"><div class="label">Voltage</div><div class="value" id="v">--</div><div class="unit">V</div></div>
  <div class="card"><div class="label">Current</div><div class="value" id="i">--</div><div class="unit">mA</div></div>
  <div class="card"><div class="label">Power</div><div class="value" id="p">--</div><div class="unit">W</div></div>
  <div class="card"><div class="label">Energy</div><div class="value" id="j">--</div><div class="unit">J</div></div>
  <div class="card"><div class="label">Energy</div><div class="value" id="wh">--</div><div class="unit">Wh</div></div>
  <div class="card"><div class="label">Charge</div><div class="value" id="mah">--</div><div class="unit">mAh</div></div>
  <div class="card"><div class="label">Uptime</div><div class="value" id="up">--</div><div class="unit">s</div></div>
</div>
<button class="btn" onclick="resetCounters()">Reset Counters</button>
<div id="status">connecting...</div>
<script>
function update(){
  fetch('/data').then(r=>r.json()).then(d=>{
    document.getElementById('v').textContent   = d.v.toFixed(3);
    document.getElementById('i').textContent   = (d.i*1000).toFixed(1);
    document.getElementById('p').textContent   = d.p.toFixed(3);
    document.getElementById('j').textContent   = d.j.toFixed(2);
    document.getElementById('wh').textContent  = d.wh.toFixed(4);
    document.getElementById('mah').textContent = d.mah.toFixed(2);
    document.getElementById('up').textContent  = d.uptime;
    document.getElementById('status').textContent = 'last update: '+new Date().toLocaleTimeString();
  }).catch(()=>{document.getElementById('status').textContent='connection error';});
}
function resetCounters(){
  fetch('/reset',{method:'POST'}).then(()=>update());
}
update();
setInterval(update,2000);
</script>
</body>
</html>)rawhtml";

// ---------------------------------------------------------------------------

class JouleMeterWebServer {
public:
  JouleMeterWebServer() : _server(80), _reader(nullptr) {}

  void begin(INA219Reader& reader) {
    _reader = &reader;

    _server.on("/",      HTTP_GET,  [this]() { handleRoot(); });
    _server.on("/data",  HTTP_GET,  [this]() { handleData(); });
    _server.on("/reset", HTTP_POST, [this]() { handleReset(); });

    _server.begin();
  }

  void handleClient() {
    _server.handleClient();
  }

private:
  ESP8266WebServer _server;
  INA219Reader*    _reader;

  void handleRoot() {
    _server.send_P(200, "text/html", DASHBOARD_HTML);
  }

  void handleData() {
    char buf[128];
    snprintf(buf, sizeof(buf),
      "{\"v\":%.3f,\"i\":%.4f,\"p\":%.4f,\"j\":%.2f,\"wh\":%.5f,\"mah\":%.3f,\"uptime\":%lu}",
      _reader->getVoltage(),
      _reader->getCurrent(),
      _reader->getPower(),
      _reader->getJoules(),
      _reader->getWh(),
      _reader->getMah(),
      _reader->getUptime());
    _server.send(200, "application/json", buf);
  }

  void handleReset() {
    _reader->resetCounters();
    _server.send(200, "application/json", "{\"ok\":true}");
  }
};
