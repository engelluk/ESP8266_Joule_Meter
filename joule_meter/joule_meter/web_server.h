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
  .graphs{display:grid;grid-template-columns:repeat(2,1fr);gap:12px;margin-top:12px;}
  @media(max-width:600px){.graphs{grid-template-columns:1fr;}}
  .graph-card{background:#16213e;border-radius:8px;padding:16px;}
  .graph-card .label{display:block;margin-bottom:10px;}
  canvas{display:block;width:100%;}
  .minmax{display:flex;justify-content:space-between;font-size:.75em;color:#888;margin-top:6px;}
  .minmax b{color:#ccc;}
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
<div class="graphs">
  <div class="graph-card">
    <span class="label">Current (last 4 min)</span>
    <canvas id="gc" height="160"></canvas>
    <div class="minmax">
      <span>Min: <b id="imin">--</b> mA</span>
      <span>Max: <b id="imax">--</b> mA</span>
    </div>
  </div>
  <div class="graph-card">
    <span class="label">Voltage (last 4 min)</span>
    <canvas id="gv" height="160"></canvas>
    <div class="minmax">
      <span>Min: <b id="vmin">--</b> V</span>
      <span>Max: <b id="vmax">--</b> V</span>
    </div>
  </div>
</div>
<button class="btn" onclick="resetCounters()">Reset Counters</button>
<div id="status">connecting...</div>
<script>
var MAX=120, ch=[], vh=[];

function drawGraph(id, data, lc, fc, fmt, zeroBase){
  var cv=document.getElementById(id);
  cv.width=cv.offsetWidth||600;
  var ctx=cv.getContext('2d'), W=cv.width, H=cv.height;
  var pl=54,pr=10,pt=10,pb=24, gW=W-pl-pr, gH=H-pt-pb;
  ctx.clearRect(0,0,W,H);
  ctx.font='11px sans-serif';
  if(data.length<2){
    ctx.fillStyle='#888';ctx.textAlign='center';
    ctx.fillText('Collecting...',W/2,H/2);return;
  }
  var n=data.length;
  var hi=Math.max.apply(null,data), lo=Math.min.apply(null,data);
  var pad=(hi-lo)*0.15+0.0001;
  var yMin=zeroBase?0:lo-pad, yMax=zeroBase?(hi<0.0001?0.1:hi*1.2):hi+pad;
  var yRange=yMax-yMin;

  for(var i=0;i<=4;i++){
    var y=pt+gH-(i/4)*gH, val=yMin+(i/4)*yRange;
    ctx.strokeStyle='#2a2a4a';ctx.lineWidth=1;
    ctx.beginPath();ctx.moveTo(pl,y);ctx.lineTo(pl+gW,y);ctx.stroke();
    ctx.fillStyle='#666';ctx.textAlign='right';
    ctx.fillText(fmt(val),pl-4,y+4);
  }

  var ts=(n-1)*2;
  ctx.fillStyle='#666';ctx.textAlign='center';
  for(var i=0;i<=4;i++){
    var x=pl+(i/4)*gW, s=Math.round((1-i/4)*ts);
    ctx.fillText(s>0?'-'+s+'s':'now',x,H-4);
  }

  var xs=[],ys=[];
  for(var i=0;i<n;i++){
    xs.push(pl+(n>1?i/(n-1):0)*gW);
    ys.push(pt+gH-((data[i]-yMin)/yRange)*gH);
  }

  ctx.beginPath();
  ctx.moveTo(xs[0],ys[0]);
  for(var i=1;i<n;i++)ctx.lineTo(xs[i],ys[i]);
  ctx.lineTo(xs[n-1],pt+gH);ctx.lineTo(xs[0],pt+gH);ctx.closePath();
  ctx.fillStyle=fc;ctx.fill();

  ctx.beginPath();
  ctx.moveTo(xs[0],ys[0]);
  for(var i=1;i<n;i++)ctx.lineTo(xs[i],ys[i]);
  ctx.strokeStyle=lc;ctx.lineWidth=2;ctx.lineJoin='round';ctx.stroke();

  ctx.beginPath();
  ctx.moveTo(pl,pt);ctx.lineTo(pl,pt+gH);ctx.lineTo(pl+gW,pt+gH);
  ctx.strokeStyle='#444';ctx.lineWidth=1;ctx.stroke();
}

function fmtI(v){return v>=1?v.toFixed(2)+'A':(v*1000).toFixed(1)+'mA';}
function fmtV(v){return v.toFixed(3)+'V';}

function drawAll(){
  drawGraph('gc',ch,'#4ea8de','rgba(78,168,222,0.12)',fmtI,true);
  drawGraph('gv',vh,'#56cfb2','rgba(86,207,178,0.12)',fmtV,false);
}

function update(){
  fetch('/data').then(r=>r.json()).then(d=>{
    document.getElementById('v').textContent   = d.v.toFixed(3);
    document.getElementById('i').textContent   = (d.i*1000).toFixed(1);
    document.getElementById('p').textContent   = d.p.toFixed(3);
    document.getElementById('j').textContent   = d.j.toFixed(2);
    document.getElementById('wh').textContent  = d.wh.toFixed(4);
    document.getElementById('mah').textContent = d.mah.toFixed(2);
    document.getElementById('up').textContent  = d.uptime;
    document.getElementById('imin').textContent = (d.imin*1000).toFixed(1);
    document.getElementById('imax').textContent = (d.imax*1000).toFixed(1);
    document.getElementById('vmin').textContent = d.vmin.toFixed(3);
    document.getElementById('vmax').textContent = d.vmax.toFixed(3);
    ch.push(d.i); if(ch.length>MAX)ch.shift();
    vh.push(d.v); if(vh.length>MAX)vh.shift();
    drawAll();
    document.getElementById('status').textContent='last update: '+new Date().toLocaleTimeString();
  }).catch(()=>{document.getElementById('status').textContent='connection error';});
}
function resetCounters(){
  fetch('/reset',{method:'POST'}).then(()=>update());
}
window.addEventListener('resize',drawAll);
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
    char buf[192];
    snprintf(buf, sizeof(buf),
      "{\"v\":%.3f,\"i\":%.4f,\"p\":%.4f,\"j\":%.2f,\"wh\":%.5f,\"mah\":%.3f,\"uptime\":%lu"
      ",\"vmin\":%.3f,\"vmax\":%.3f,\"imin\":%.4f,\"imax\":%.4f}",
      _reader->getVoltage(),
      _reader->getCurrent(),
      _reader->getPower(),
      _reader->getJoules(),
      _reader->getWh(),
      _reader->getMah(),
      _reader->getUptime(),
      _reader->getVoltageMin(),
      _reader->getVoltageMax(),
      _reader->getCurrentMin(),
      _reader->getCurrentMax());
    _reader->resetMinMax();  // start fresh window for next poll
    _server.send(200, "application/json", buf);
  }

  void handleReset() {
    _reader->resetCounters();
    _server.send(200, "application/json", "{\"ok\":true}");
  }
};
