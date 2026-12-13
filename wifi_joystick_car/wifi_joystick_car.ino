#include "secrets.h"
#include <WiFi.h>
#include <WebServer.h>

// --- WiFi Credentials ---
const char* ssid = SECRET_WIFI_SSID;
const char* password = SECRET_WIFI_PASSWORD;

// --- Motor Pins ---
int enA = 14;
int in1 = 27;
int in2 = 26;
int enB = 32;
int in3 = 25;
int in4 = 33;

// --- PWM Properties ---
const int freq = 1000;
const int resolution = 8;
const int minPWM = 150;
const int maxPWM = 255;

WebServer server(80);

// --- Function Prototypes ---
void handleJoystick();
void rotateLeft();
void rotateRight();
void stopMotors();

// --- HTML Control Panel ---
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML><html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no">
  <title>Robotics Control</title>
  <style>
    body { font-family: 'Segoe UI', sans-serif; text-align: center; background-color: #1a1a2e; color: #00d2ff; margin: 0; overflow: hidden; touch-action: none; }
    #container { display: flex; flex-direction: column; align-items: center; justify-content: center; height: 100vh; }
    canvas { background: #16213e; border: 3px solid #00d2ff; border-radius: 50%; box-shadow: 0 0 25px #00d2ff55; }
    .ui { margin-top: 20px; display: flex; gap: 10px; }
    .btn { padding: 15px; border: 2px solid #00d2ff; background: transparent; color: #00d2ff; border-radius: 10px; font-weight: bold; width: 110px; }
    .btn:active { background: #00d2ff; color: #1a1a2e; }
    h2 { margin: 10px 0; letter-spacing: 5px; text-shadow: 0 0 10px #00d2ff; }
  </style>
</head>
<body>
  <div id="container">
    <h2>ROBOTICS</h2>
    <canvas id="joystick" width="280" height="280"></canvas>
    <div class="ui">
      <button class="btn" onmousedown="sendStatic('L')" onmouseup="sendStatic('S')" ontouchstart="sendStatic('L')" ontouchend="sendStatic('S')">ROTATE L</button>
      <button class="btn" onclick="sendStatic('S')" style="border-color:#ff416c; color:#ff416c;">STOP</button>
      <button class="btn" onmousedown="sendStatic('R')" onmouseup="sendStatic('S')" ontouchstart="sendStatic('R')" ontouchend="sendStatic('S')">ROTATE R</button>
    </div>
  </div>
  <script>
    const canvas = document.getElementById('joystick');
    const ctx = canvas.getContext('2d');
    let width = canvas.width; let height = canvas.height;
    let centerX = width / 2; let centerY = height / 2;
    let stickX = centerX; let stickY = centerY;
    let active = false;

    function draw() {
      ctx.clearRect(0, 0, width, height);
      ctx.beginPath(); ctx.arc(centerX, centerY, 80, 0, Math.PI*2);
      ctx.strokeStyle = '#302b63'; ctx.lineWidth = 4; ctx.stroke();
      ctx.beginPath(); ctx.arc(stickX, stickY, 45, 0, Math.PI*2);
      ctx.fillStyle = '#00d2ff'; ctx.fill();
    }

    function handleInput(e) {
      if(!active) return;
      let touch = e.touches ? e.touches[0] : e;
      let rect = canvas.getBoundingClientRect();
      let x = touch.clientX - rect.left - centerX;
      let y = touch.clientY - rect.top - centerY;
      let dist = Math.sqrt(x*x + y*y);
      if (dist > 100) { x *= 100/dist; y *= 100/dist; }
      stickX = x + centerX; stickY = y + centerY;
      draw();
      // Send raw coordinates -100 to 100
      let sendX = Math.round((x / 100) * 100);
      let sendY = Math.round(-(y / 100) * 100);
      fetch(`/joy?x=${sendX}&y=${sendY}`);
    }

    canvas.addEventListener('mousedown', () => active = true);
    canvas.addEventListener('touchstart', (e) => { active = true; e.preventDefault(); });
    window.addEventListener('mousemove', handleInput);
    window.addEventListener('touchmove', handleInput, {passive: false});
    window.addEventListener('mouseup', () => { active = false; reset(); });
    window.addEventListener('touchend', () => { active = false; reset(); });

    function reset() {
      stickX = centerX; stickY = centerY; draw();
      fetch(`/joy?x=0&y=0`);
    }
    function sendStatic(cmd) { fetch(`/move?dir=${cmd}`); }
    draw();
  </script>
</body>
</html>)rawliteral";

void setup() {
  Serial.begin(115200);
  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);
  pinMode(in3, OUTPUT);
  pinMode(in4, OUTPUT);

  ledcAttachChannel(enA, freq, resolution, 0);
  ledcAttachChannel(enB, freq, resolution, 1);

  WiFi.softAP(ssid, password);
  server.on("/", []() {
    server.send_P(200, "text/html", index_html);
  });
  server.on("/joy", handleJoystick);
  server.on("/move", []() {
    String dir = server.arg("dir");
    if (dir == "L") rotateLeft();
    else if (dir == "R") rotateRight();
    else stopMotors();
    server.send(200, "text/plain", "OK");
  });
  server.begin();
}

void loop() {
  server.handleClient();
}

void handleJoystick() {
  int x = server.arg("x").toInt();  // Range -100 to 100
  int y = server.arg("y").toInt();  // Range -100 to 100

  if (abs(x) < 10 && abs(y) < 10) {
    stopMotors();
    server.send(200, "text/plain", "STOP");
    return;
  }

  // 1. Calculate Magnitude (Total push distance)
  float magnitude = sqrt(x * x + y * y);
  if (magnitude > 100) magnitude = 100;

  // 2. Map Magnitude to the 150 - 255 range
  int speed = map(magnitude, 0, 100, minPWM, maxPWM);

  int leftSpeed = speed;
  int rightSpeed = speed;

  // 3. Differential Steering based on X axis
  // If moving Right (x > 0), decrease Right motor
  if (x > 0) {
    rightSpeed = speed - map(x, 0, 100, 0, speed);
  }
  // If moving Left (x < 0), decrease Left motor
  else if (x < 0) {
    leftSpeed = speed - map(abs(x), 0, 100, 0, speed);
  }

  // 4. Direction Control (Forward/Backward)
  if (y >= 0) {
    digitalWrite(in1, HIGH);
    digitalWrite(in2, LOW);
    digitalWrite(in3, LOW);
    digitalWrite(in4, HIGH);
  } else {
    digitalWrite(in1, LOW);
    digitalWrite(in2, HIGH);
    digitalWrite(in3, HIGH);
    digitalWrite(in4, LOW);
  }

  ledcWrite(enA, leftSpeed);
  ledcWrite(enB, rightSpeed);

  Serial.print("L: ");
  Serial.print(leftSpeed);
  Serial.print(" | R: ");
  Serial.println(rightSpeed);
  server.send(200, "text/plain", "OK");
}

void rotateLeft() {
  digitalWrite(in1, LOW);
  digitalWrite(in2, HIGH);
  digitalWrite(in3, LOW);
  digitalWrite(in4, HIGH);
  ledcWrite(enA, 0);
  ledcWrite(enB, maxPWM);
}

void rotateRight() {
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
  ledcWrite(enA, maxPWM);
  ledcWrite(enB, 0);
}

void stopMotors() {
  digitalWrite(in1, LOW);
  digitalWrite(in2, LOW);
  digitalWrite(in3, LOW);
  digitalWrite(in4, LOW);
  ledcWrite(enA, 0);
  ledcWrite(enB, 0);
}