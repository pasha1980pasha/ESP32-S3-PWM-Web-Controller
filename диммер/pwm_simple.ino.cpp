#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>

// Wi-Fi настройки
const char* ssid = "GalaxyM";
const char* password = "www111www";

WebServer server(80);

// Параметры ШИМ
const int PWM_PIN = 15;
const int PWM_CHANNEL = 0;
int pwmFreq = 1000;        // Гц
int pwmDutyPercent = 50;   // %
int pwmResolution = 8;     // бит (8, 10, 12)

void updatePWM() {
  ledcSetup(PWM_CHANNEL, pwmFreq, pwmResolution);
  ledcAttachPin(PWM_PIN, PWM_CHANNEL);
  int maxVal = (1 << pwmResolution) - 1;
  int duty = (pwmDutyPercent * maxVal) / 100;
  ledcWrite(PWM_CHANNEL, duty);
  Serial.printf("PWM: %d Hz, %d%%, %d bit\n", pwmFreq, pwmDutyPercent, pwmResolution);
}

String buildWebPage() {
  String resChecked8 = (pwmResolution == 8) ? "checked" : "";
  String resChecked10 = (pwmResolution == 10) ? "checked" : "";
  String resChecked12 = (pwmResolution == 12) ? "checked" : "";

  String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>ESP32-S3 PWM Control</title>
  <style>
    body { font-family: Arial, padding: 15px; background: #f5f5f5; }
    h2 { color: #333; }
    label { display: block; margin: 12px 0 4px; font-weight: bold; }
    input[type="range"] { width: 65%; }
    input[type="number"] { width: 25%; margin-left: 5%; padding: 4px; }
    .control-group { display: flex; align-items: center; }
    .radio-group { margin: 8px 0; }
    .radio-group label { display: inline; margin-right: 15px; font-weight: normal; }
    .info { background: #fff; padding: 10px; border-radius: 5px; margin: 15px 0; }
    .value { color: #0066cc; font-weight: bold; }
  </style>
</head>
<body>
  <h2>ESP32-S3 PWM Регулятор</h2>
  
  <div class="info">
    <div>Пин: <b>GPIO15</b></div>
    <div>Разрешение: <span id="resVal" class="value">)rawliteral" + String(pwmResolution) + R"rawliteral(</span> бит</div>
  </div>

  <!-- Частота: грубая + плавная -->
  <label>Частота ШИМ (Гц)</label>
  <div class="control-group">
    <input type="range" id="freqCoarse" min="1" max="20000" step="100" value=")rawliteral" + String(pwmFreq) + R"rawliteral(" oninput="setFreq(this.value, true)">
    <input type="number" id="freqInput" min="1" max="20000" value=")rawliteral" + String(pwmFreq) + R"rawliteral(" oninput="setFreq(this.value, false)">
  </div>
  <div>Текущая: <span id="freqVal" class="value">)rawliteral" + String(pwmFreq) + R"rawliteral(</span> Гц</div>

  <!-- Скважность -->
  <label>Скважность (%)</label>
  <div class="control-group">
    <input type="range" id="dutySlider" min="0" max="100" value=")rawliteral" + String(pwmDutyPercent) + R"rawliteral(" oninput="setDuty(this.value)">
    <input type="number" id="dutyInput" min="0" max="100" value=")rawliteral" + String(pwmDutyPercent) + R"rawliteral(" oninput="setDuty(this.value)" style="width:25%">
  </div>
  <div>Текущая: <span id="dutyVal" class="value">)rawliteral" + String(pwmDutyPercent) + R"rawliteral(</span>%</div>

  <!-- Битность -->
  <label>Разрешение (битность)</label>
  <div class="radio-group">
    <label><input type="radio" name="res" value="8" )rawliteral" + resChecked8 + R"rawliteral(" onchange="setRes(8)"> 8 бит (0–255)</label>
    <label><input type="radio" name="res" value="10" )rawliteral" + resChecked10 + R"rawliteral(" onchange="setRes(10)"> 10 бит (0–1023)</label>
    <label><input type="radio" name="res" value="12" )rawliteral" + resChecked12 + R"rawliteral(" onchange="setRes(12)"> 12 бит (0–4095)</label>
  </div>

  <script>
    function setFreq(val, isCoarse) {
      let v = parseInt(val);
      if (isNaN(v)) v = 1000;
      if (v < 1) v = 1;
      if (v > 20000) v = 20000;
      document.getElementById('freqVal').textContent = v;
      document.getElementById('freqInput').value = v;
      if (isCoarse) document.getElementById('freqCoarse').value = v;
      fetch('/set?freq=' + v);
    }
    function setDuty(val) {
      let v = parseInt(val);
      if (isNaN(v)) v = 50;
      if (v < 0) v = 0;
      if (v > 100) v = 100;
      document.getElementById('dutyVal').textContent = v;
      document.getElementById('dutySlider').value = v;
      document.getElementById('dutyInput').value = v;
      fetch('/set?duty=' + v);
    }
    function setRes(bits) {
      document.getElementById('resVal').textContent = bits;
      fetch('/set?res=' + bits);
    }
  </script>
</body>
</html>
)rawliteral";
  return html;
}

void handleRoot() {
  server.send(200, "text/html", buildWebPage());
}

void handleSet() {
  if (server.hasArg("freq")) {
    pwmFreq = server.arg("freq").toInt();
    if (pwmFreq < 1) pwmFreq = 1;
    if (pwmFreq > 20000) pwmFreq = 20000;
  }
  if (server.hasArg("duty")) {
    pwmDutyPercent = server.arg("duty").toInt();
    if (pwmDutyPercent < 0) pwmDutyPercent = 0;
    if (pwmDutyPercent > 100) pwmDutyPercent = 100;
  }
  if (server.hasArg("res")) {
    int newRes = server.arg("res").toInt();
    if (newRes == 8 || newRes == 10 || newRes == 12) {
      pwmResolution = newRes;
    }
  }
  updatePWM();
  server.send(200, "text/plain", "OK");
}

void setup() {
  Serial.begin(115200);
  WiFi.softAP(ssid, password);
  WiFi.softAPConfig(IPAddress(10, 0, 0, 1), IPAddress(10, 0, 0, 1), IPAddress(255, 255, 255, 0));
  pinMode(PWM_PIN, OUTPUT);
  updatePWM();
  server.on("/", handleRoot);
  server.on("/set", handleSet);
  server.begin();
  Serial.println("Готово. Подключайтесь к GalaxyM (пароль: www111www)");
  Serial.println("Веб: http://10.0.0.1");
}

void loop() {
  server.handleClient();
}