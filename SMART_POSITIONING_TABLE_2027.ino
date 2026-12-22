
#include <WiFi.h>
#include <WebServer.h>

// Lifehackstogo
// SMART POSITIONING TABLE 2027

#define IN1 16
#define IN2 17
#define IN3 18
#define IN4 19

const char* ssid = "Lifehackstogo-Table";
const char* password = "Table2027";

WebServer server(80);

const int pins[4] = {IN1, IN2, IN3, IN4};

// Motor step sequence
const byte sequence[4][4] = {
  {1,0,0,0},
  {0,0,1,0},
  {0,1,0,0},
  {0,0,0,1}
};

// Table diameter: 548 mm
// Rubber roller: 18 mm

long stepsPerTurn = 6089;
long currentStep = 0;
long targetStep = 0;

int phase = 0;
int direction = 1;
int speedPercent = 50;

bool running = false;
bool continuous = false;

unsigned long lastStep = 0;
unsigned long stepInterval = 5030;

// MOTOR CONTROL

void releaseMotor() {

  for(int i=0; i<4; i++) {
    digitalWrite(pins[i], LOW);
  }
}

void stopMotor() {

  running = false;
  continuous = false;

  releaseMotor();
}

void motorStep(int dir) {

  // Positive angle = counterclockwise

  phase = (phase + dir + 4) % 4;

  for(int i=0; i<4; i++) {
    digitalWrite(pins[i], sequence[phase][i]);
  }

  currentStep += dir;
}

float getAngle() {

  long pos = currentStep % stepsPerTurn;

  if(pos < 0) pos += stepsPerTurn;

  return pos * 360.0 / stepsPerTurn;
}

void moveToAngle(float angle) {

  angle = constrain(angle, 0.0f, 360.0f);

  long wanted = lround(
    angle * stepsPerTurn / 360.0
  ) % stepsPerTurn;

  long pos = currentStep % stepsPerTurn;

  if(pos < 0) pos += stepsPerTurn;

  long delta = wanted - pos;

  // Shortest rotation

  if(delta > stepsPerTurn / 2)
    delta -= stepsPerTurn;

  if(delta < -stepsPerTurn / 2)
    delta += stepsPerTurn;

  targetStep = currentStep + delta;

  direction = delta >= 0 ? 1 : -1;

  continuous = false;
  running = delta != 0;

  if(!running) releaseMotor();
}

// WEB INTERFACE

const char webpage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>

<meta charset="UTF-8">

<meta name="viewport"
content="width=device-width, initial-scale=1">

<title>SMART POSITIONING TABLE 2027</title>

<style>

* {
  box-sizing:border-box;
  -webkit-tap-highlight-color:transparent;
}

body {
  background:#101820;
  color:white;
  font-family:Arial,sans-serif;
  text-align:center;
  margin:10px;
}

.container {
  max-width:550px;
  margin:auto;
}

h1 {
  font-size:24px;
  color:#00d9ff;
  margin-bottom:5px;
}

.subtitle {
  color:#90a4ae;
  font-size:13px;
  letter-spacing:2px;
}

.online {
  color:#00e676;
  font-size:14px;
  margin:15px;
}

.panel {
  background:#172531;
  border:1px solid #334155;
  border-radius:18px;
  padding:12px;
  margin:12px 0;
}

.dial {
  width:100%;
  max-width:380px;
}

.grid4 {
  display:grid;
  grid-template-columns:repeat(4,minmax(0,1fr));
  gap:8px;
}

.grid3 {
  display:grid;
  grid-template-columns:repeat(3,minmax(0,1fr));
  gap:8px;
}

.grid2 {
  display:grid;
  grid-template-columns:repeat(2,minmax(0,1fr));
  gap:10px;
}

.tile {
  background:#223342;
  border:2px solid #3b5062;
  border-radius:14px;
  padding:8px;
  cursor:pointer;
  color:white;
  font-weight:bold;
  font-size:17px;
  touch-action:manipulation;
}

.tile:active {
  transform:scale(.94);
  background:#385367;
}

.tile svg {
  display:block;
  width:100%;
  max-width:85px;
  margin:auto;
}

.tile.active {
  border-color:var(--c);
  box-shadow:0 0 12px var(--c);
}

.angleLabel {
  font-size:22px;
  font-weight:bold;
}

.section {
  color:#90a4ae;
  font-size:14px;
  font-weight:bold;
  letter-spacing:2px;
  margin:12px 0;
}

input[type=number] {
  width:125px;
  background:#101820;
  border:1px solid #547085;
  color:#00d9ff;
  border-radius:10px;
  padding:12px;
  font-size:22px;
  text-align:center;
}

input[type=range] {
  width:95%;
  accent-color:#00d9ff;
  height:25px;
}

.go {
  background:#159447;
  color:white;
  border:none;
  border-radius:10px;
  padding:12px 22px;
  font-size:22px;
  cursor:pointer;
}

.speed {
  color:#00d9ff;
  font-size:30px;
  font-weight:bold;
}

.logo {
  color:#00d9ff;
  font-size:23px;
  font-weight:bold;
  margin:22px;
}

.small {
  font-size:13px;
  color:#90a4ae;
}

.calibrationIcon {
  max-width:140px !important;
}

.calibrationLabel {
  display:block;
  font-size:20px;
  margin-top:8px;
}

</style>
</head>

<body>
<div class="container">

<h1>SMART POSITIONING TABLE</h1>

<div class="subtitle">
2027 | PRECISION MOTION CONTROL
</div>

<div class="online" id="connection">
&#9679; SYSTEM ONLINE
</div>

<!-- POSITION DISPLAY -->

<div class="panel">

<svg class="dial" viewBox="0 0 360 350">

<circle cx="180" cy="175" r="127"
fill="#101820"
stroke="#344b5c"
stroke-width="8"/>

<circle cx="180" cy="175" r="102"
fill="#192b39"
stroke="#344b5c"
stroke-width="2"/>

<g id="ticks"></g>
<g id="labels"></g>

<g id="pointer"
transform="rotate(90 180 175)">

<path id="pointerShape"
d="M180 50 L160 79 H171 V109
H189 V79 H200 Z"
fill="#00e676"/>

</g>

<text x="180" y="156"
fill="#90a4ae"
font-size="12"
text-anchor="middle">
TABLE POSITION
</text>

<text id="angle"
x="180" y="197"
fill="#00e676"
font-size="42"
font-weight="bold"
text-anchor="middle">
0.0&#176;
</text>

<text id="status"
x="180" y="223"
fill="#00e676"
font-size="13"
font-weight="bold"
text-anchor="middle">
READY
</text>

</svg>

<div class="small">
TARGET: <span id="targetDisplay">0&#176;</span>
</div>

</div>

<!-- POSITION CONTROL -->

<div class="panel">

<div class="section">POSITION CONTROL</div>

<div class="grid4" id="angleButtons"></div>

<p class="section">CUSTOM ANGLE</p>

<input id="target"
type="number"
min="0" max="360"
step="0.1"
value="90">

<button class="go" onclick="goCustom()">
&#9654; GO
</button>

</div>

<!-- MANUAL CONTROL -->

<div class="panel">

<div class="section">MANUAL CONTROL</div>

<div class="grid3">

<button class="tile" onclick="cmd('/left')">

<svg viewBox="0 0 80 80">

<path d="M40 12 A28 28 0 1 1 12 40"
fill="none"
stroke="#00d9ff"
stroke-width="10"
stroke-linecap="round"/>

<path d="M5 25 L12 49 L30 30 Z"
fill="#00d9ff"/>

</svg>

<span style="color:#00d9ff">LEFT</span>

<p class="small">CCW</p>

</button>

<button class="tile" onclick="cmd('/stop')">

<svg viewBox="0 0 80 80">

<polygon
points="25,5 55,5 75,25 75,55
55,75 25,75 5,55 5,25"
fill="#e32636"
stroke="#ff7777"
stroke-width="2"/>

<rect x="25" y="25"
width="30" height="30"
rx="3" fill="white"/>

</svg>

<span style="color:#ff5252">STOP</span>

</button>

<button class="tile" onclick="cmd('/right')">

<svg viewBox="0 0 80 80">

<path d="M40 12 A28 28 0 1 0 68 40"
fill="none"
stroke="#ff9100"
stroke-width="10"
stroke-linecap="round"/>

<path d="M75 25 L68 49 L50 30 Z"
fill="#ff9100"/>

</svg>

<span style="color:#ff9100">RIGHT</span>

<p class="small">CW</p>

</button>

</div>
</div>

<!-- SPEED CONTROL -->

<div class="panel">

<div class="section">MOTOR SPEED</div>

<svg viewBox="0 0 100 65" width="100">

<path d="M10 55 A40 40 0 0 1 90 55"
fill="none"
stroke="#00d9ff"
stroke-width="7"
stroke-linecap="round"/>

<g id="speedPointer">

<path d="M50 55L50 22"
stroke="#ffb300"
stroke-width="5"
stroke-linecap="round"/>

</g>

<circle cx="50" cy="55" r="6"
fill="#ffb300"/>

</svg>

<div class="speed">
<span id="speedValue">50</span>%
</div>

<input id="speedSlider"
type="range" min="1" max="100"
value="50"
oninput="changeSpeed(this.value)"
onchange="saveSpeed(this.value)">

<div style="display:flex;
justify-content:space-between;
font-size:30px">

<span>&#128034;</span>
<span>&#128007;</span>

</div>

</div>

<!-- CALIBRATION -->

<div class="panel">

<div class="section">CALIBRATION</div>

<div class="grid2">

<button class="tile" onclick="setZero()">

<svg class="calibrationIcon"
viewBox="0 0 100 100">

<circle cx="50" cy="50" r="32"
fill="none"
stroke="#ffb300"
stroke-width="7"/>

<circle cx="50" cy="50" r="12"
fill="#ffb300"/>

<path d="M50 3V31 M50 69V97
M3 50H31 M69 50H97"
stroke="#ffb300"
stroke-width="7"
stroke-linecap="round"/>

</svg>

<span class="calibrationLabel"
style="color:#ffb300">
SET ZERO
</span>

<p class="small">Reference position</p>

</button>

<button class="tile" onclick="cmd('/turn')">

<svg class="calibrationIcon"
viewBox="0 0 100 100">

<path d="M79 25 A37 37 0 1 0 86 65"
fill="none"
stroke="#00e676"
stroke-width="10"
stroke-linecap="round"/>

<path d="M89 5V39H55Z"
fill="#00e676"/>

<text x="50" y="61"
fill="#00e676"
font-size="24"
font-weight="bold"
text-anchor="middle">
360&#176;
</text>

</svg>

<span class="calibrationLabel"
style="color:#00e676">
360&#176; TEST
</span>

<p class="small">Full revolution</p>

</button>

</div>

<!-- CALIBRATION VALUE -->

<div class="panel">

<svg viewBox="0 0 100 100"
width="70" height="70">

<g fill="#00d9ff">

<rect x="41" y="3"
width="18" height="94" rx="4"/>

<rect x="3" y="41"
width="94" height="18" rx="4"/>

<rect x="41" y="3"
width="18" height="94" rx="4"
transform="rotate(45 50 50)"/>

<rect x="41" y="3"
width="18" height="94" rx="4"
transform="rotate(-45 50 50)"/>

<circle cx="50" cy="50" r="35"/>

</g>

<circle cx="50" cy="50" r="17"
fill="#172531"/>

</svg>

<p class="section">
STEPS PER REVOLUTION
</p>

<p class="small">
Precision adjustment
</p>

<div style="display:flex;
align-items:center;
justify-content:center;
gap:15px">

<input id="steps"
type="number"
value="6089"
min="100"
max="1000000"
style="width:145px;font-size:30px">

<button class="tile"
onclick="saveSteps()"
style="background:#2463a5">

<svg viewBox="0 0 80 60"
style="width:65px">

<path d="M5 30L22 47L58 10
M30 30L47 47L76 15"
fill="none"
stroke="white"
stroke-width="7"
stroke-linecap="round"
stroke-linejoin="round"/>

</svg>

SET

</button>

</div>

<p id="calibrationStatus"
style="color:#00e676;font-size:13px">
READY
</p>

</div>

<!-- MOTOR STEP COUNTER -->

<div class="panel">

<div class="section">MOTOR STEPS</div>

<svg viewBox="0 0 100 40" width="100">

<path d="M0 20H20L30 5L45 35
L60 5L75 20H100"
fill="none"
stroke="#00d9ff"
stroke-width="4"/>

</svg>

<div id="count"
style="color:#00d9ff;
font-size:38px;
font-weight:bold;
font-family:monospace">
000000
</div>

</div>

</div>

<div class="logo">Lifehackstogo</div>

</div>

<script>

const DEG = String.fromCharCode(176);

const colors = [
  "#00e676",
  "#00d9ff",
  "#4285ff",
  "#bb86fc",
  "#ff5252",
  "#ff9100",
  "#ffdf00",
  "#00c9a7"
];

// ANGLE BUTTONS
// 0 = RIGHT
// 90 = UP
// 180 = LEFT
// 270 = DOWN

let buttons = "";

for(let i=0; i<8; i++) {

  let a = i*45;
  let c = colors[i];

  buttons += `
  <button class="tile"
  id="btn${a}"
  style="--c:${c}"
  onclick="go(${a})">

  <svg viewBox="0 0 90 90">

  <g transform="rotate(${90-a} 45 45)">

  <path d="M45 8 L16 39 H32 V79
  H58 V39 H74 Z"
  fill="${c}"/>

  </g>

  </svg>

  <span class="angleLabel"
  style="color:${c}">
  ${a}${DEG}
  </span>

  </button>`;
}

document.getElementById("angleButtons")
.innerHTML = buttons;

// ANALOG DISPLAY
// Mathematical coordinate system

let ticks = "";
let labels = "";

for(let a=0; a<360; a+=5) {

  let r = (90-a)*Math.PI/180;

  let major = a%45===0;

  let inner = major ? 109 : 120;
  let outer = 130;

  let x1 = 180+inner*Math.sin(r);
  let y1 = 175-inner*Math.cos(r);

  let x2 = 180+outer*Math.sin(r);
  let y2 = 175-outer*Math.cos(r);

  let c = major
    ? colors[a/45]
    : "#78909c";

  ticks += `
  <line x1="${x1}" y1="${y1}"
  x2="${x2}" y2="${y2}"
  stroke="${c}"
  stroke-width="${major?5:1.5}"/>`;

  if(major) {

    let x = 180+150*Math.sin(r);
    let y = 179-150*Math.cos(r);

    labels += `
    <text x="${x}" y="${y}"
    fill="${c}"
    font-size="13"
    font-weight="bold"
    text-anchor="middle">
    ${a}${DEG}
    </text>`;
  }
}

document.getElementById("ticks")
.innerHTML = ticks;

document.getElementById("labels")
.innerHTML = labels;

// COMMANDS

async function cmd(path) {

  try {

    let r = await fetch(path,{
      cache:'no-store'
    });

    if(!r.ok) {
      alert(await r.text());
      return false;
    }

    return true;

  } catch(e) {

    document.getElementById("connection")
    .innerText="CONNECTION LOST";

    return false;
  }
}

function go(a) {
  cmd('/move?a='+a);
}

function goCustom() {

  let a = Number(
    document.getElementById("target").value
  );

  if(a>=0 && a<=360) {
    go(a);
  }
}

// SET ZERO

async function setZero() {

  let ok = await cmd('/zero');

  let status = document.getElementById(
    "calibrationStatus"
  );

  if(ok) {

    status.innerText="ZERO POSITION SET";
    status.style.color="#00e676";

    update();

  } else {

    status.innerText="ZERO SET FAILED";
    status.style.color="#ff5252";
  }
}

// SPEED CONTROL

function changeSpeed(v) {

  document.getElementById("speedValue")
  .innerText=v;

  let rotation = -90+(v*1.8);

  document.getElementById("speedPointer")
  .setAttribute("transform",
  "rotate("+rotation+" 50 55)");
}

function saveSpeed(v) {
  cmd('/speed?v='+v);
}

// CALIBRATION

async function saveSteps() {

  let v = Number(
    document.getElementById("steps").value
  );

  if(!Number.isInteger(v) ||
     v<100 || v>1000000) {

    alert("INVALID CALIBRATION VALUE");
    return;
  }

  let ok = await cmd('/calibrate?v='+v);

  let status = document.getElementById(
    "calibrationStatus"
  );

  status.innerText = ok
    ? "CALIBRATION SET: "+v
    : "CALIBRATION FAILED";

  status.style.color = ok
    ? "#00e676"
    : "#ff5252";
}

// LIVE MONITORING

let firstUpdate = true;
let updating = false;

async function update() {

  if(updating) return;

  updating = true;

  try {

    let r = await fetch('/status',{
      cache:'no-store'
    });

    let d = await r.json();

    let a = d.angle;
    let c = colors[Math.round(a/45)%8];

    document.getElementById("angle")
    .textContent=a.toFixed(1)+DEG;

    document.getElementById("angle")
    .setAttribute("fill",c);

    // 0 degrees = right
    // Positive rotation = CCW

    document.getElementById("pointer")
    .setAttribute("transform",
      'rotate('+(90-a)+' 180 175)');

    document.getElementById("pointerShape")
    .setAttribute("fill",c);

    let status=document.getElementById("status");

    status.textContent=d.running
      ? "MOVING"
      : "READY";

    status.setAttribute("fill",
      d.running ? "#ffb300" : "#00e676");

    document.getElementById("count")
    .innerText=
      (d.steps<0?"-":"")+
      String(Math.abs(d.steps)).padStart(6,"0");

    document.getElementById("targetDisplay")
    .innerText=d.continuous
      ? "CONTINUOUS"
      : d.target.toFixed(1)+DEG;

    document.getElementById("connection")
    .innerText="SYSTEM ONLINE";

    document.getElementById("connection")
    .style.color="#00e676";

    for(let i=0;i<8;i++) {

      let b=document.getElementById(
        "btn"+i*45
      );

      let diff=Math.abs(a-i*45);
      diff=Math.min(diff,360-diff);

      b.classList.toggle(
        "active", !d.running && diff<0.5
      );
    }

    if(firstUpdate) {

      document.getElementById("steps")
      .value=d.calibration;

      document.getElementById("speedSlider")
      .value=d.speed;

      changeSpeed(d.speed);

      firstUpdate=false;
    }

  } catch(e) {

    document.getElementById("connection")
    .innerText="DISCONNECTED";

    document.getElementById("connection")
    .style.color="#ff5252";

    document.getElementById("status")
    .textContent="OFFLINE";

  } finally {

    updating=false;
  }
}

setInterval(update,300);
update();

</script>

</body>
</html>
)rawliteral";

// ESP32 SETUP

void setup() {

  Serial.begin(115200);

  for(int i=0;i<4;i++) {
    pinMode(pins[i],OUTPUT);
  }

  releaseMotor();

  WiFi.mode(WIFI_AP);
  WiFi.softAP(ssid,password);

  Serial.println(WiFi.softAPIP());

  server.on("/", []() {

    server.sendHeader("Cache-Control","no-store");

    server.send_P(
      200,
      "text/html; charset=UTF-8",
      webpage
    );
  });

  // POSITION

  server.on("/move", []() {

    if(!server.hasArg("a")) {

      server.send(
        400,"text/plain","MISSING ANGLE"
      );

      return;
    }

    moveToAngle(server.arg("a").toFloat());

    server.send(200,"text/plain","OK");
  });

  // LEFT = CCW = POSITIVE

  server.on("/left", []() {

    direction=1;
    continuous=true;
    running=true;

    server.send(200,"text/plain","OK");
  });

  // RIGHT = CW = NEGATIVE

  server.on("/right", []() {

    direction=-1;
    continuous=true;
    running=true;

    server.send(200,"text/plain","OK");
  });

  // STOP

  server.on("/stop", []() {

    stopMotor();

    targetStep=currentStep;

    server.send(200,"text/plain","OK");
  });

  // SET ZERO

  server.on("/zero", []() {

    stopMotor();

    currentStep=0;
    targetStep=0;

    server.sendHeader(
      "Cache-Control","no-store"
    );

    server.send(200,"text/plain","OK");
  });

  // 360 DEGREE TEST - CCW

  server.on("/turn", []() {

    targetStep=currentStep+stepsPerTurn;

    direction=1;
    continuous=false;
    running=true;

    server.send(200,"text/plain","OK");
  });

  // MOTOR SPEED

  server.on("/speed", []() {

    speedPercent=constrain(
      server.arg("v").toInt(),1,100
    );

    stepInterval=map(
      speedPercent,1,100,8000,2000
    );

    server.send(200,"text/plain","OK");
  });

  // CALIBRATION

  server.on("/calibrate", []() {

    if(running) {

      server.send(
        409,"text/plain","STOP MOTOR FIRST"
      );

      return;
    }

    long value=server.arg("v").toInt();

    if(value<100 || value>1000000) {

      server.send(
        400,"text/plain","INVALID VALUE"
      );

      return;
    }

    stepsPerTurn=value;
    targetStep=currentStep;

    server.send(200,"text/plain","OK");
  });

  // STATUS

  server.on("/status", []() {

    long t=targetStep%stepsPerTurn;

    if(t<0) t+=stepsPerTurn;

    float targetAngle=
      t*360.0/stepsPerTurn;

    String json="{\"angle\":";

    json+=String(getAngle(),2);

    json+=",\"target\":";
    json+=String(targetAngle,2);

    json+=",\"steps\":";
    json+=String(currentStep);

    json+=",\"calibration\":";
    json+=String(stepsPerTurn);

    json+=",\"speed\":";
    json+=String(speedPercent);

    json+=",\"running\":";
    json+=(running?"true":"false");

    json+=",\"continuous\":";
    json+=(continuous?"true":"false");

    json+="}";

    server.sendHeader(
      "Cache-Control","no-store"
    );

    server.send(
      200,"application/json",json
    );
  });

  server.begin();
}

// MAIN LOOP

void loop() {

  server.handleClient();

  if(!running) return;

  unsigned long now=micros();

  if(now-lastStep>=stepInterval) {

    lastStep=now;

    motorStep(direction);

    if(!continuous &&
       currentStep==targetStep) {

      stopMotor();
    }
  }
}
