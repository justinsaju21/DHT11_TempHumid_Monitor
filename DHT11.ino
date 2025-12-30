#include <WiFi.h>
#include <WiFiClient.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <DHT.h>
#include <ArduinoJson.h>

#include "secrets.h"

const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;

WebServer server(80);
DHT dht(26, DHT11);

bool powerState = true;
bool celsius = true;

float readDHTTemperature() {
  float t = dht.readTemperature();
  if (isnan(t)) {
    Serial.println("Failed to read from DHT sensor!");
    return -1;
  }
  return t;
}

float readDHTHumidity() {
  float h = dht.readHumidity();
  if (isnan(h)) {
    Serial.println("Failed to read from DHT sensor!");
    return -1;
  }
  return h;
}

void handleSensorData() {
  if (!powerState) {
    DynamicJsonDocument doc(128);
    doc["error"] = "Device Off";
    String output;
    serializeJson(doc, output);
    server.send(503, "application/json", output);
    return;
  }

  float temp = readDHTTemperature();
  float hum = readDHTHumidity();

  DynamicJsonDocument doc(128);

  if (isnan(temp) || isnan(hum) || temp == -1 || hum == -1) {
    doc["error"] = "Sensor read error";
    String output;
    serializeJson(doc, output);
    server.send(500, "application/json", output);
  } else {
    doc["temperature"] = temp;
    doc["humidity"] = hum;
    doc["celsius"] = celsius;
    String output;
    serializeJson(doc, output);
    server.send(200, "application/json", output);
  }
  delay(2000);
}

void handlePowerToggle() {
  powerState = !powerState;
  String response = "{\"power\": " + String(powerState ? "true" : "false") + "}";
  server.send(200, "application/json", response);
}

void handleTempToggle() {
  celsius = !celsius;
  String response = "{\"celsius\": " + String(celsius ? "true" : "false") + "}";
  server.send(200, "application/json", response);
}

void handleRoot() {
  String html = R"rawliteral(
    <!DOCTYPE html>
    <html>
    <head>
      <meta name="viewport" content="width=device-width, initial-scale=1.0">
      <title>Smart Sensor Dashboard</title>
      <meta charset="UTF-8">
      <link rel="stylesheet" href="https://stackpath.bootstrapcdn.com/bootstrap/4.5.2/css/bootstrap.min.css">
      <link rel="stylesheet" href="https://cdnjs.cloudflare.com/ajax/libs/font-awesome/5.15.1/css/all.min.css">
      <style>
        body { font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif; background-color: #f0f0f0; color: #333; margin: 0; padding: 0; transition: background-color 0.5s ease, color 0.5s ease; display: flex; flex-direction: column; align-items: center; }
        .dashboard { width: 90%; max-width: 600px; margin: 30px 0; padding: 30px; background-color: #e0e0e0; border-radius: 15px; box-shadow: 0 10px 20px rgba(0, 0, 0, 0.15); transition: background-color 0.5s ease; display: flex; flex-direction: column; align-items: center; }
        h1 { text-align: center; margin-bottom: 20px; color: #007bff; transition: color 0.5s ease; }
        .sensor-card { text-align: center; padding: 25px; border-radius: 12px; box-shadow: 0 4px 8px rgba(0, 0, 0, 0.1); transition: box-shadow 0.3s ease; background-color: #f9f9f9; width: 100%; margin-bottom: 20px; }
        .sensor-card:hover { box-shadow: 0 8px 16px rgba(0, 0, 0, 0.15); }
        .sensor-icon { font-size: 3em; margin-bottom: 15px; color: #007bff; transition: color 0.5s ease; }
        .sensor-value { font-size: 2em; font-weight: 600; color: #28a745; transition: color 0.5s ease; }
        .sensor-unit { font-size: 1em; color: #6c757d; transition: color 0.5s ease; }
        .toggle-button { display: block; width: 150px; margin: 15px auto; padding: 15px; border: none; border-radius: 10px; color: white; font-weight: 600; cursor: pointer; transition: background-color 0.3s ease, transform 0.2s; }
        .theme-toggle { background-color: #007bff; }
        .power-toggle.on { background-color: #28a745; }
        .power-toggle.off { background-color: #dc3545; }
        .temp-toggle { background-color: #ffc107; color: black; }
        .toggle-button:hover { transform: scale(1.05); }
        .dark-mode { background-color: #1a1a1a; color: #d4d4d4; }
        .dark-mode .dashboard, .dark-mode .sensor-card { background-color: #252525; }
        .dark-mode .theme-toggle { background-color: #3498db; }
        .error-message { color: #dc3545; text-align: center; margin-top: 10px; }
        .dimmed { filter: brightness(0.6); }
        .disabled { pointer-events: none; opacity: 0.6; }
        @keyframes fadeIn { from { opacity: 0; } to { opacity: 1; } }
        .fade-in { animation: fadeIn 0.5s ease; }
        .color-scale {
          width: 100%;
          height: 25px;
          background: linear-gradient(to right, #0000ff, #00ffff, #00ff00, #ffff00, #ff8000, #ff0000);
          margin-bottom: 20px; /* Scale on top */
          border-radius: 12px;
          position: relative;
        }
        .color-scale-arrow {
          position: absolute;
          bottom: -18px;
          width: 0;
          height: 0;
          border-left: 12px solid transparent;
          border-right: 12px solid transparent;
          border-top: 18px solid black;
        }
        .color-scale-labels {
          display: flex;
          justify-content: space-between;
          margin-top: 8px;
          font-size: 0.9em;
          color: #6c757d;
          width: calc(100% + 10px); /* Slightly wider to accommodate labels */
          margin-left: -5px; /* adjust the margin to center it */
        }
        .color-scale-labels span {
          text-align: center; /* Center text within each label */
          flex-grow: 1; /* Distribute space evenly */
        }
        .controls {
          width: 100%;
          display: flex;
          justify-content: center;
          flex-wrap: wrap; /* Allow buttons to wrap to next line if needed */
        }
      </style>
    </head>
    <body onload="loadTheme(); updateValues(); loadPowerState();">
      <div class="dashboard fade-in">
        <h1>Smart Sensor Dashboard</h1>
        <div class="color-scale">
          <div id="tempArrow" class="color-scale-arrow"></div>
        </div>
        <div class="color-scale-labels">
          <span>0°C</span>
          <span>20°C</span>
          <span>40°C</span>
          <span>60°C</span>
          <span>80°C</span>
          <span>100°C</span>
        </div>
        <div class="sensor-card">
          <i class="fas fa-thermometer-half sensor-icon"></i>
          <div id="tempValue" class="sensor-value">--</div>
          <span id="tempUnit" class="sensor-unit">&deg;C</span>
          <button id="tempToggleButton" class="toggle-button temp-toggle" onclick="toggleTemp()">°F</button>
          <p id="tempError" class="error-message"></p>
        </div>
        <div class="sensor-card">
          <i class="fas fa-tint sensor-icon"></i>
          <div id="humValue" class="sensor-value">--</div>
          <span class="sensor-unit">%%</span>
          <p id="humError" class="error-message"></p>
        </div>
        <div class="controls">
          <button id="themeButton" class="toggle-button theme-toggle" onclick="toggleTheme()">Toggle Theme</button>
          <button id="powerButton" class="toggle-button power-toggle" onclick="togglePower()"></button>
        </div>
      </div>
      <script>
        function toggleTheme() {
          if(!getPower()){return;}
          let body = document.body;
          let theme = body.classList.contains('dark-mode') ? 'light-mode' : 'dark-mode';
          body.className = theme;
          localStorage.setItem('theme', theme);
        }
        function loadTheme() {
          let savedTheme = localStorage.getItem('theme') || 'light-mode';
          document.body.className = savedTheme;
        }
        function togglePower() {
          fetch('/powerToggle')
            .then(response => response.json())
            .then(data => {
              updatePowerDisplay(data.power);
              localStorage.setItem('powerState', data.power);
              updateBodyDim();
              updateButtons();
            });
        }
        function updatePowerDisplay(power) {
          let button = document.getElementById('powerButton');
          button.textContent = power ? 'ON' : 'OFF';
          button.className = power ? 'toggle-button power-toggle on' : 'toggle-button power-toggle off';
        }
        function loadPowerState() {
          let savedPower = localStorage.getItem('powerState');
          let power = savedPower === 'true' || savedPower === null ? true : false;
          updatePowerDisplay(power);
          updateBodyDim();
          updateButtons();
        }
        function updateBodyDim() {
          let savedPower = localStorage.getItem('powerState');
          let power = savedPower === 'true' || savedPower === null ? true : false;
          document.body.classList.toggle('dimmed', !power);
        }
        function updateValues() {
          setInterval(() => {
            fetch('/sensorData')
              .then(response => response.json())
              .then(data => {
                if (data.error) {
                  console.error(data.error);
                  document.getElementById('tempValue').textContent = '--';
                  document.getElementById('humValue').textContent = '--';
                  document.getElementById('tempError').textContent = data.error;
                  document.getElementById('humError').textContent = data.error;
                } else {
                  let temp = data.temperature;
                  let isCelsius = data.celsius;
                  if (!isCelsius) {
                    temp = (temp * 9/5) + 32;
                  }
                  document.getElementById('tempValue').textContent = temp.toFixed(2);
                  document.getElementById('humValue').textContent = data.humidity.toFixed(2);
                  document.getElementById('tempError').textContent = '';
                  document.getElementById('humError').textContent = '';
                  document.getElementById('tempUnit').textContent = isCelsius ? '°C' : '°F';
                  document.getElementById('tempToggleButton').textContent = isCelsius ? '°F' : '°C';
                  updateTempArrow(temp, isCelsius);
                }
              })
              .catch(error => {
                console.error('Error fetching data:', error);
                  document.getElementById('tempValue').textContent = '--';
                  document.getElementById('humValue').textContent = '--';
                  document.getElementById('tempError').textContent = 'Network Error';
                  document.getElementById('humError').textContent = 'Network Error';
              });
          }, 2000);
        }
        function updateButtons(){
          let power = getPower();
          document.getElementById('themeButton').classList.toggle('disabled', !power);
          document.getElementById('tempToggleButton').classList.toggle('disabled', !power);
        }
        function getPower(){
          let savedPower = localStorage.getItem('powerState');
          return savedPower === 'true' || savedPower === null ? true : false;
        }
        function toggleTemp(){
          if(!getPower()){return;}
          fetch('/tempToggle')
            .then(response => response.json())
            .then(data => {
              fetch('/sensorData');
            });
        }
        function updateTempArrow(temp, isCelsius) {
          if (!isCelsius) {
            temp = (temp - 32) * 5/9;
          }
          let position = (temp / 100) * 100;
          position = Math.max(0, Math.min(position, 100));
          document.getElementById('tempArrow').style.left = `calc(${position}% - 12px)`;
        }
      </script>
    </body>
    </html>
  )rawliteral";
  server.send(200, "text/html; charset=utf-8", html);
}

void setup(void) {
  Serial.begin(115200);
  dht.begin();

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.println("");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.print("Connected to ");
  Serial.println(ssid);
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  if (MDNS.begin("esp32")) {
    Serial.println("MDNS responder started");
  }
  server.on("/", handleRoot);
  server.on("/sensorData", handleSensorData);
  server.on("/powerToggle", handlePowerToggle);
  server.on("/tempToggle", handleTempToggle);

  server.begin();
  Serial.println("HTTP server started");
}

void loop(void) {
  server.handleClient();
  delay(2);
}