// Phone remote control: the ESP32 hosts a Wi-Fi access point and a web page
//
// 1. Set your own AP_PASS below (at least 8 characters) and upload.
// 2. Connect the phone to the "LineRobot" network.
// 3. Open http://192.168.4.1 and hold an arrow to drive; release to stop.
//
// The robot also stops by itself if no command arrives for 500 ms.
//
// L298N : IN1 26, IN2 27 (left) | IN3 14, IN4 33 (right) | ENA 25, ENB 4
//         GPIO 25/4 stay HIGH; speed is PWM on IN1..IN4.

#define USE_SR04  false  // true: block forward motion near obstacles (TRIG 5, ECHO 18)
#define USE_SERVO false  // true: adds a servo slider (GPIO 13, needs the ESP32Servo library)

#include <WiFi.h>
#include <WebServer.h>
#if USE_SERVO
#include <ESP32Servo.h>
Servo servo;
#endif

#define ENA 25
#define IN1 26
#define IN2 27
#define ENB 4
#define IN3 14
#define IN4 33
#define TRIG 5
#define ECHO 18
#define SERVO_PIN 13

const char* AP_SSID = "LineRobot";
const char* AP_PASS = "change-me-123";
const int   SAFE_CM = 15;  // forward motion is blocked below this distance

WebServer server(80);
int curL = 0, curR = 0;
unsigned long lastCmd = 0;
float distCm = 999;

const char PAGE[] PROGMEM = R"HTML(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no">
<title>Robot control</title><style>
body{font-family:sans-serif;text-align:center;background:#16202c;color:#fff;margin:0;padding:12px;user-select:none;-webkit-user-select:none}
.g{display:grid;grid-template-columns:repeat(3,90px);gap:10px;justify-content:center;margin:16px 0}
button{height:90px;font-size:34px;border:0;border-radius:16px;background:#2d6cdf;color:#fff;touch-action:none}
button:active{background:#f39c12}.s{background:#c0392b}
.r{margin:14px 0}input[type=range]{width:80%}#d{font-size:26px;font-weight:bold}.h{display:none}
</style></head><body>
<h2>Line robot</h2>
<div id="d" class="h">-- cm</div>
<div class="g">
<span></span><button data-l="1" data-r="1">&#9650;</button><span></span>
<button data-l="-1" data-r="1">&#9664;</button><button class="s" data-l="0" data-r="0">&#9632;</button><button data-l="1" data-r="-1">&#9654;</button>
<span></span><button data-l="-1" data-r="-1">&#9660;</button><span></span>
</div>
<div class="r">Speed: <b id="sv">160</b><br><input id="sp" type="range" min="80" max="255" value="160"></div>
<div class="r h" id="sb">Sensor angle: <b id="av">90</b>&deg;<br><input id="an" type="range" min="0" max="180" value="90"></div>
<script>
let dir=null,sp=document.getElementById('sp'),an=document.getElementById('an');
function send(l,r){fetch('/m?l='+l+'&r='+r).catch(()=>{})}
function tick(){if(dir){let s=+sp.value;send(dir[0]*s,dir[1]*s)}}
setInterval(tick,150);
document.querySelectorAll('button').forEach(b=>{
 const d=[+b.dataset.l,+b.dataset.r];
 const on=e=>{e.preventDefault();dir=(d[0]||d[1])?d:null;if(!dir)send(0,0);else tick()};
 const off=e=>{e.preventDefault();dir=null;send(0,0)};
 b.addEventListener('pointerdown',on);b.addEventListener('pointerup',off);
 b.addEventListener('pointerleave',off);b.addEventListener('pointercancel',off);
});
sp.oninput=()=>document.getElementById('sv').textContent=sp.value;
an.oninput=()=>{document.getElementById('av').textContent=an.value;fetch('/s?a='+an.value)};
fetch('/cfg').then(r=>r.text()).then(t=>{
 if(t[0]=='1'){document.getElementById('d').classList.remove('h');
  setInterval(()=>fetch('/d').then(r=>r.text()).then(x=>document.getElementById('d').textContent=x+' cm').catch(()=>{}),500)}
 if(t[1]=='1')document.getElementById('sb').classList.remove('h');
});
</script></body></html>
)HTML";

void motor(int a, int b, int spd) {
  spd = constrain(spd, -255, 255);
  analogWrite(a, spd > 0 ? spd : 0);
  analogWrite(b, spd < 0 ? -spd : 0);
}
void drive(int l, int r) { curL = l; curR = r; motor(IN1, IN2, l); motor(IN3, IN4, r); }

float readCm() {
#if USE_SR04
  digitalWrite(TRIG, LOW);  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH); delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  unsigned long us = pulseIn(ECHO, HIGH, 25000);
  return us == 0 ? 999 : us / 58.0;
#else
  return 999;
#endif
}

void handleMove() {
  int l = server.arg("l").toInt(), r = server.arg("r").toInt();
  if (USE_SR04 && l > 0 && r > 0 && distCm < SAFE_CM) { l = 0; r = 0; }
  drive(l, r);
  lastCmd = millis();
  server.send(200, "text/plain", "ok");
}

void setup() {
  Serial.begin(115200);
  pinMode(ENA, OUTPUT); digitalWrite(ENA, HIGH);
  pinMode(ENB, OUTPUT); digitalWrite(ENB, HIGH);
  int outs[] = {IN1, IN2, IN3, IN4};
  for (int p : outs) pinMode(p, OUTPUT);
#if USE_SR04
  pinMode(TRIG, OUTPUT); pinMode(ECHO, INPUT);
#endif
  drive(0, 0);
#if USE_SERVO
  servo.setPeriodHertz(50);
  servo.attach(SERVO_PIN, 500, 2400);
  servo.write(90);
#endif

  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.printf("\nWiFi: %s / %s  ->  http://%s\n", AP_SSID, AP_PASS, WiFi.softAPIP().toString().c_str());

  server.on("/", []() { server.send_P(200, "text/html", PAGE); });
  server.on("/m", handleMove);
  server.on("/cfg", []() { server.send(200, "text/plain", String(USE_SR04 ? "1" : "0") + (USE_SERVO ? "1" : "0")); });
  server.on("/s", []() {
#if USE_SERVO
    servo.write(constrain(server.arg("a").toInt(), 0, 180));
#endif
    server.send(200, "text/plain", "ok");
  });
  server.on("/d", []() { server.send(200, "text/plain", distCm > 500 ? String("--") : String((int)distCm)); });
  server.begin();
}

unsigned long lastPing = 0;
void loop() {
  server.handleClient();
  // Failsafe: stop when the connection drops
  if (millis() - lastCmd > 500 && (curL || curR)) drive(0, 0);
#if USE_SR04
  if (millis() - lastPing > 100) {
    lastPing = millis();
    distCm = readCm();
    if (curL > 0 && curR > 0 && distCm < SAFE_CM) drive(0, 0);
  }
#endif
}
