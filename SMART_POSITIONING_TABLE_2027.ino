#include <WiFi.h>
#include <WebServer.h>
#include <math.h>

// Lifehackstogo — SMART POSITIONING TABLE 2027
// Release reconstruction from documented prototype settings.
// Select ESP32 Dev Module. Classic ESP32 GPIO 16–19.
// Unipolar six-wire motor via ULN2003 outputs; never drive coils from GPIO.
const char* ssid = "Lifehackstogo-Table";
const char* password = "Table2027";  // Demo AP password: change for your build.
WebServer server(80);

const uint8_t IN1 = 16, IN2 = 17, IN3 = 18, IN4 = 19;
const uint8_t pins[4] = {IN1, IN2, IN3, IN4};
const uint8_t sequence[4][4] = {
  {1,0,0,0}, {0,0,1,0}, {0,1,0,0}, {0,0,0,1}
};

// Calibrated TABLE revolution, not a motor revolution.
long stepsPerTurn = 6089;
long currentStep = 0, targetStep = 0;
uint8_t stepIndex = 0;
int speedPercent = 50;
uint32_t stepInterval = 5030, lastStep = 0; // microseconds
enum Mode { IDLE, POSITION, CONTINUOUS };
Mode mode = IDLE;
int direction = 1; // +1 = counterclockwise in the documented assembly.

void releaseMotor() {
  for (uint8_t i=0; i<4; i++) digitalWrite(pins[i], LOW);
}
long wrapStep(long s) {
  long n = s % stepsPerTurn;
  return n < 0 ? n + stepsPerTurn : n;
}
float angle() {
  return 360.0f * wrapStep(currentStep) / stepsPerTurn;
}
void stopMotor() {
  mode = IDLE;
  currentStep = wrapStep(currentStep);
  targetStep = currentStep;
  releaseMotor();
}
void startPosition(long delta) {
  stopMotor();
  if (delta == 0) return;
  direction = delta > 0 ? 1 : -1;
  targetStep = currentStep + delta;
  lastStep = micros();
  mode = POSITION;
}
void gotoAngle(float deg) {
  long wanted = wrapStep(lroundf(deg / 360.0f * stepsPerTurn));
  long delta = wanted - wrapStep(currentStep);
  // Shortest route, with the positive direction preferred for an exact tie.
  if (delta < -(stepsPerTurn / 2)) delta += stepsPerTurn;
  if (delta > stepsPerTurn / 2) delta -= stepsPerTurn;
  startPosition(delta);
}
void startContinuous(int dir) {
  stopMotor();
  direction = dir;
  lastStep = micros();
  mode = CONTINUOUS;
}
void serviceMotor() {
  if (mode == IDLE) return;
  uint32_t now = micros();
  if ((uint32_t)(now - lastStep) < stepInterval) return;
  lastStep = now;
  stepIndex = (stepIndex + (direction > 0 ? 1 : 3)) % 4;
  for (uint8_t i = 0; i < 4; i++) digitalWrite(pins[i], sequence[stepIndex][i]);
  currentStep += direction;
  if (mode == CONTINUOUS) currentStep = wrapStep(currentStep);
}
void ok() { server.send(200, "text/plain", "OK"); }
void invalid(const char* msg) { server.send(400, "text/plain", msg); }
void sendStatus() {
  String s = "{\"angle\":" + String(angle(), 1);
  s += ",\"speed\":" + String(speedPercent);
  s += ",\"stepsPerTurn\":" + String(stepsPerTurn);
  s += ",\"moving\":"; s += (mode == IDLE ? "false" : "true");
  s += "}";
  server.send(200, "application/json", s);
}

const char page[] PROGMEM = R"TABLEPAGE(
<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>SMART POSITIONING TABLE 2027</title>
<style>
*{box-sizing:border-box}body{margin:0;padding:14px;background:#111b31;color:#f2f6ff;font:16px Arial,sans-serif}
main{max-width:680px;margin:auto}h1{text-align:center;color:#72d7ff;font-size:clamp(20px,4vw,27px);margin:8px 0}
#online{text-align:center;color:#76ef9c;font-size:13px;font-weight:bold;margin:8px}
section{background:#233354;border:1px solid #40537d;border-radius:14px;padding:12px;margin:12px 0}
h2{font-size:13px;letter-spacing:1.6px;text-align:center;margin:2px 0 10px;color:#c5d5ef}
svg{display:block;width:min(100%,390px);margin:auto}svg text{font-family:Arial,sans-serif;text-anchor:middle}
#needle{transition:transform .18s linear}#angle{font-size:32px;font-weight:bold;fill:#fff}#motion{fill:#8ff0af;font-size:12px;font-weight:bold}
.grid{display:grid;grid-template-columns:repeat(4,1fr);gap:8px}
button{color:#fff;border:0;border-radius:12px;background:#35476d;padding:10px 6px;font-weight:bold;font-size:15px;cursor:pointer;min-height:64px}
button:active{filter:brightness(1.3)}button:focus-visible,input:focus-visible{outline:3px solid #7dd3fc}
.symbol{display:block;font:800 38px/1 Arial,sans-serif;margin-bottom:4px}
.green{color:#a5f878}.blue{color:#71dafa}.violet{color:#c8a9ff}.pink{color:#ffa7cf}.orange{color:#ffb589}.yellow{color:#ffe66c}.aqua{color:#81ffd5}
.red{color:#ff7979}.triplet{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}
.row{display:flex;gap:8px;align-items:center;margin-top:8px}input[type=number]{min-width:0;width:100%;padding:12px;border:1px solid #657ba4;border-radius:9px;color:white;background:#142039;font-size:18px}
.go{background:#239658;min-height:45px;padding:9px 18px;font-size:18px;white-space:nowrap}input[type=range]{width:100%;accent-color:#70d9ff}
#speedLabel{text-align:center;font-size:26px;font-weight:bold;color:#8ce7ff}footer{text-align:center;color:#adc3e0;font-size:13px;margin:16px}
#notice{min-height:18px;color:#ffca76;text-align:center;font-size:13px}
</style></head>
<body><main><h1>SMART POSITIONING TABLE</h1>
<div id="online">CONNECTING...</div>
<section><h2>LIVE TABLE POSITION</h2>
<svg viewBox="0 0 320 268" aria-label="Angle indicator">
<circle cx="160" cy="134" r="101" fill="#192743" stroke="#90a5ca" stroke-width="2"/>
<circle cx="160" cy="134" r="83" fill="none" stroke="#4b628c" stroke-dasharray="2 7" stroke-width="9"/>
<g fill="#ccdcfa" font-size="12" font-weight="bold">
<text x="281" y="139">0°</text><text x="246" y="51">45°</text><text x="160" y="20">90°</text><text x="74" y="51">135°</text>
<text x="36" y="139">180°</text><text x="74" y="226">225°</text><text x="160" y="254">270°</text><text x="246" y="226">315°</text></g>
<g id="needle"><path d="M225 124 L247 124 L247 116 L264 134 L247 152 L247 144 L225 144 Z" fill="#8efc70"/></g>
<text id="angle" x="160" y="132">0.0°</text><text id="motion" x="160" y="157">READY</text>
</svg></section>
<section><h2>POSITION CONTROL</h2><div class="grid">
<button class="green" onclick="move(0)"><span class="symbol">➜</span>0°</button>
<button class="blue" onclick="move(45)"><span class="symbol">↗</span>45°</button>
<button class="violet" onclick="move(90)"><span class="symbol">↑</span>90°</button>
<button class="pink" onclick="move(135)"><span class="symbol">↖</span>135°</button>
<button class="orange" onclick="move(180)"><span class="symbol">←</span>180°</button>
<button class="yellow" onclick="move(225)"><span class="symbol">↙</span>225°</button>
<button class="aqua" onclick="move(270)"><span class="symbol">↓</span>270°</button>
<button class="blue" onclick="move(315)"><span class="symbol">↘</span>315°</button>
</div><div class="row"><input id="custom" type="number" min="0" max="360" step="0.1" value="125" aria-label="Custom angle">
<button class="go" onclick="customMove()">GO</button></div>
</section>
<section><h2>MANUAL CONTROL</h2><div class="triplet">
<button class="blue" onclick="cmd('/left')"><span class="symbol">↶</span>LEFT</button>
<button class="red" onclick="cmd('/stop')"><span class="symbol">■</span>STOP</button>
<button class="yellow" onclick="cmd('/right')"><span class="symbol">↷</span>RIGHT</button></div></section>
<section><h2>MOTOR SPEED</h2><div id="speedLabel">50%</div>
<input id="speed" type="range" min="1" max="100" value="50" aria-label="Motor speed">
</section>
<section><h2>CALIBRATION</h2><div class="triplet" style="grid-template-columns:1fr 1fr">
<button class="yellow" onclick="cmd('/zero')"><span class="symbol">◎</span>SET ZERO</button>
<button class="green" onclick="cmd('/turn')"><span class="symbol">⟳</span>360° TEST</button></div>
<div class="row"><input id="calibration" type="number" min="100" max="1000000" step="1" value="6089" aria-label="Steps per table revolution">
<button class="go" onclick="calibrate()">SAVE</button></div></section>
<div id="notice"></div><footer>Lifehackstogo · ESP32 Wi-Fi Control · 2027</footer>
</main><script>
const el = id => document.getElementById(id);
let speedTouched=false, calibrating=false, requesting=false;
async function cmd(path){
 try{const r=await fetch(path,{cache:'no-store'});if(!r.ok)throw Error(await r.text());el('notice').textContent='';await status();}
 catch(e){el('notice').textContent=e.message;}
}
function move(a){cmd('/move?angle='+encodeURIComponent(a));}
function customMove(){const a=el('custom').valueAsNumber;if(Number.isFinite(a)&&a>=0&&a<=360)move(a);else el('notice').textContent='Enter an angle from 0 to 360°';}
function calibrate(){const n=el('calibration').valueAsNumber;if(Number.isInteger(n)&&n>=100&&n<=1000000)cmd('/calibrate?steps='+n);else el('notice').textContent='Enter valid steps per table revolution';}
el('speed').addEventListener('input',e=>{speedTouched=true;el('speedLabel').textContent=e.target.value+'%';});
el('speed').addEventListener('change',e=>{speedTouched=false;cmd('/speed?value='+e.target.value);});
el('calibration').addEventListener('focus',()=>calibrating=true);el('calibration').addEventListener('blur',()=>calibrating=false);
async function status(){
 if(requesting)return;requesting=true;
 try{const r=await fetch('/status',{cache:'no-store'});if(!r.ok)throw Error();const s=await r.json();el('online').textContent='SYSTEM ONLINE';el('online').style.color='#76ef9c';
 el('angle').textContent=Number(s.angle).toFixed(1)+'°';el('needle').setAttribute('transform','rotate('+(-s.angle)+' 160 134)');
 el('motion').textContent=s.moving?'MOVING':'READY';el('motion').setAttribute('fill',s.moving?'#ffe276':'#8ff0af');
 if(!speedTouched){el('speed').value=s.speed;el('speedLabel').textContent=s.speed+'%';}
 if(!calibrating)el('calibration').value=s.stepsPerTurn;
 }catch(e){el('online').textContent='DISCONNECTED';el('online').style.color='#ff8080';}finally{requesting=false;}
}
status();setInterval(status,250);
</script></body></html>
)TABLEPAGE";

void setup() {
  Serial.begin(115200);
  for (uint8_t i=0; i<4; i++) pinMode(pins[i], OUTPUT);
  releaseMotor();
  WiFi.mode(WIFI_AP);
  WiFi.softAP(ssid, password);
  Serial.println(WiFi.softAPIP());
  server.on("/", [](){server.send_P(200, "text/html", page);});
  server.on("/status", sendStatus);
  server.on("/move", [](){
    if(!server.hasArg("angle")) return invalid("Specify angle=0..360");
    float a=server.arg("angle").toFloat();
    if(!isfinite(a)||a<0||a>360) return invalid("Angle must be 0..360");
    gotoAngle(a);ok();
  });
  server.on("/left", [](){startContinuous(1);ok();});
  server.on("/right", [](){startContinuous(-1);ok();});
  server.on("/stop", [](){stopMotor();ok();});
  server.on("/zero", [](){stopMotor();currentStep=0;targetStep=0;ok();});
  server.on("/turn", [](){startPosition(stepsPerTurn);ok();});
  server.on("/speed", [](){
    if(!server.hasArg("value")) return invalid("Specify value=1..100");
    int n=server.arg("value").toInt();
    if(n<1||n>100) return invalid("Speed must be 1..100");
    speedPercent=n;stepInterval=map(n,1,100,8000,2000);ok();
  });
  server.on("/calibrate", [](){
    if(!server.hasArg("steps")) return invalid("Specify steps");
    long n=server.arg("steps").toInt();
    if(n<100||n>1000000) return invalid("Invalid steps per turn");
    stopMotor();stepsPerTurn=n;currentStep=0;targetStep=0;ok();
  });
  server.begin();
}
void loop() {
  server.handleClient();
  // Finish the final pulse before switching all four outputs off.
  if (mode == POSITION && currentStep == targetStep) {
    if ((uint32_t)(micros() - lastStep) >= stepInterval) stopMotor();
  } else {
    serviceMotor();
  }
}
