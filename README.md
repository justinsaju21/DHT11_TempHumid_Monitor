# Smart Sensor Dashboard (ESP32 + DHT11)

A responsive, web-based dashboard hosted on an ESP32 microcontroller that monitors temperature and humidity in real-time using a DHT11 sensor.

## Features

- **Real-Time Monitoring**: Displays live temperature and humidity data.
- **Interactive Dashboard**:
  - **Dark/Light Mode**: Toggle between themes.
  - **Unit Conversion**: Switch between Celsius (°C) and Fahrenheit (°F).
  - **Power Control**: Soft power toggle to simulate turning the device capabilities on/off.
- **Visual Feedback**:
  - Dynamic color scale indicating temperature severity.
  - Status indicators for sensor errors or network issues.

## Hardware Requirements

- **ESP32 Development Board**
- **DHT11 Temperature & Humidity Sensor**
- Jumper wires & Breadboard

## Software Requirements

- **Arduino IDE** (or VS Code with PlatformIO/Arduino extension)
- **Required Libraries**:
  - `WiFi` (Built-in for ESP32)
  - `WebServer` (Built-in for ESP32)
  - `ESPmDNS` (Built-in for ESP32)
  - `DHT sensor library` by Adafruit
  - `ArduinoJson` by Benoit Blanchon

## Setup & Circuit

### Wiring
- **DHT11 Data Pin**: GPIO **26** (Make sure to verify/change `DHT dht(26, DHT11);` in the code if you use a different pin).
- **VCC**: 3.3V or 5V (depending on your specific DHT11 module).
- **GND**: GND.

### Configuration
1. Open the project folder.
2. Create a new file named `secrets.h`.
3. Add your WiFi credentials in the following format:
   ```cpp
   #ifndef SECRETS_H
   #define SECRETS_H

   const char* WIFI_SSID = "YOUR_WIFI_SSID";
   const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

   #endif
   ```
4. The `DHT11.ino` file is already configured to read from this file.


## Installation

1. Install the required libraries in Arduino IDE via **Tools > Manage Libraries**.
2. Select your ESP32 board in **Tools > Board**.
3. Compile and Upload the sketch to your ESP32.
4. Open the Serial Monitor (Baud Rate: **115200**) to view the assigned IP address.
5. Enter the IP address in your web browser to access the dashboard.
