# DHT22 Integration with ESP32 for CanSats

Complete tutorial for integrating DHT22 temperature and humidity sensor with ESP32 for CanSat missions, including JSON formatting and MQTT telemetry support.

---

## 📋 Table of Contents

- [Overview](#overview)
- [Hardware Requirements](#hardware-requirements)
- [Wiring Diagram](#wiring-diagram)
- [Software Setup](#software-setup)
- [Code Explanation](#code-explanation)
- [JSON Integration](#json-integration)
- [MQTT Integration](#mqtt-integration)
- [Testing & Validation](#testing--validation)
- [CanSat Mission Integration](#cansat-mission-integration)
- [Troubleshooting](#troubleshooting)
- [Advanced Features](#advanced-features)

---

## 🎯 Overview

The DHT22 (also known as AM2302) is a digital temperature and humidity sensor ideal for CanSat environmental monitoring missions. This tutorial covers basic sensor integration, JSON data formatting, and MQTT telemetry transmission.

### Key Features

- **Temperature Measurement**: -40°C to 80°C (±0.5°C accuracy)
- **Humidity Measurement**: 0-100% RH (±2-5% accuracy)
- **Single Wire Protocol**: Uses only one GPIO pin
- **Low Power**: Perfect for battery-powered CanSat missions
- **No Bus Conflicts**: Works alongside I2C sensors (BMP280, MPU6050)

---

## 🔧 Hardware Requirements

### Components

| Component | Quantity | Notes |
|-----------|----------|-------|
| ESP32 Development Board | 1 | Any variant (DevKit, WROOM, etc.) |
| DHT22 Sensor | 1 | Or DHT11 (change code accordingly) |
| Pull-up Resistor | 1 | 4.7kΩ - 10kΩ (often built into modules) |
| Jumper Wires | 3 | Male-to-Female recommended |
| Breadboard | 1 | Optional, for prototyping |

### DHT22 Specifications

- **Operating Voltage**: 3.3V - 5V
- **Operating Current**: 1-1.5mA (measuring), 40-50μA (standby)
- **Sampling Rate**: 0.5 Hz (one reading every 2 seconds)
- **Resolution**: Temperature 0.1°C, Humidity 0.1%

---

## 🔌 Wiring Diagram

### DHT22 Pinout (4-pin version)

```
  Front View (Grid Facing You)
  ┌─────────────────┐
  │  █ █ █ █ █ █ █  │
  │  █ █ █ █ █ █ █  │
  └─┬───┬───┬───┬───┘
    │   │   │   │
    1   2   3   4
```

### Pin Connections

| DHT22 Pin | Name | Connect To | Notes |
|-----------|------|------------|-------|
| 1 | VCC | ESP32 3.3V or 5V | 5V provides better signal |
| 2 | DATA | ESP32 GPIO4 | **Add 4.7kΩ pull-up resistor to VCC** |
| 3 | NC | Not Connected | Leave unconnected |
| 4 | GND | ESP32 GND | Common ground |

### Pull-up Resistor

**Important**: DHT22 requires a pull-up resistor on the DATA line!

```
    VCC (3.3V/5V)
        │
       ┌┴┐
       │ │  4.7kΩ Resistor
       └┬┘
        │
    ────┴──── GPIO4 (DATA)
```

**Note**: Many DHT22 modules have built-in pull-up resistors. Check your module before adding an external one.

### Complete Wiring Schematic

```
ESP32                DHT22 Sensor
┌─────────┐          ┌──────────┐
│         │          │          │
│  3.3V   ├─────────┤ 1 (VCC)  │
│         │          │          │
│  GPIO4  ├─────┬───┤ 2 (DATA) │
│         │     │   │          │
│         │    ┌┴┐  │ 3 (NC)   │
│         │    │R│  │          │
│         │    └┬┘  │          │
│  GND    ├─────┴───┤ 4 (GND)  │
│         │          │          │
└─────────┘          └──────────┘
     R = 4.7kΩ pull-up resistor
```

---

## 💻 Software Setup

### PlatformIO Configuration

Ensure your `platformio.ini` file includes these dependencies:

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
lib_deps = 
    adafruit/DHT sensor library@^1.4.4
    adafruit/Adafruit Unified Sensor@^1.1.9
    bblanchon/ArduinoJson@^6.21.3
monitor_speed = 115200
```

### Required Libraries

1. **DHT sensor library** (by Adafruit) - Main sensor driver
2. **Adafruit Unified Sensor** - Sensor abstraction layer
3. **ArduinoJson** - JSON serialization for telemetry

### Installation

```bash
# Using PlatformIO CLI
pio lib install "DHT sensor library"
pio lib install "Adafruit Unified Sensor"
pio lib install "ArduinoJson"
```

Or add via PlatformIO IDE:
1. Open PlatformIO Home
2. Libraries → Search
3. Install each library

---

## 📝 Code Explanation

### Line-by-Line Breakdown

#### 1. Include Libraries

```cpp
#include <Arduino.h>
#include <DHT.h>
#include <Adafruit_Sensor.h>
#include <ArduinoJson.h>
```

- **Arduino.h**: Core ESP32/Arduino functions
- **DHT.h**: Main DHT sensor library - handles the proprietary single-wire protocol
- **Adafruit_Sensor.h**: Provides compatibility with other Adafruit sensors (BMP280, MPU6050)
- **ArduinoJson.h**: JSON serialization for structured data transmission (MQTT-ready)

#### 2. Define Pin and Sensor Type

```cpp
#define DHTPIN 4
#define DHTTYPE DHT22
```

- **DHTPIN**: GPIO pin number for data line (can be any available GPIO)
- **DHTTYPE**: Sensor model - use `DHT11` for DHT11, `DHT22` for DHT22/AM2302

**Avoid these pins on ESP32**:
- GPIO 0, 2, 5, 12, 15 (strapping pins - can cause boot issues)
- GPIO 6-11 (connected to flash memory)

#### 3. Create Sensor Object

```cpp
DHT dht(DHTPIN, DHTTYPE);
```

Initializes the DHT sensor instance with specified pin and type. This creates the interface to communicate with the sensor using the single-wire protocol.

#### 4. Setup Function

```cpp
void setup() {
  Serial.begin(115200);  // Start serial at 115200 baud
  dht.begin();           // Initialize DHT22 sensor
}
```

- **Serial.begin(115200)**: Opens serial communication for debugging/monitoring
  - 115200 baud = fast data transmission
  - Good for real-time telemetry
- **dht.begin()**: Initializes sensor
  - Handles internal calibration
  - Configures timing for single-wire protocol

#### 5. Loop Function - Reading Sensor

```cpp
float humidity = dht.readHumidity();
float temperature = dht.readTemperature();
```

- **readHumidity()**: Returns relative humidity (0-100%)
  - Uses DHT22's proprietary protocol
  - Accuracy: ±2-5% RH (best at 20-80% range)
- **readTemperature()**: Returns temperature in Celsius
  - Default unit is Celsius
  - Use `dht.readTemperature(true)` for Fahrenheit
  - Accuracy: ±0.5°C

#### 6. Error Handling

```cpp
if (isnan(humidity) || isnan(temperature)) {
  Serial.println("Failed to read from DHT22!");
  return;
}
```

**isnan()** checks for "Not a Number" (NaN) values, which indicate:
- Sensor read failure
- Loose wiring/connection
- Missing pull-up resistor
- Reading too fast (< 2 seconds between reads)
- Sensor malfunction

#### 7. JSON Document Creation

```cpp
StaticJsonDocument<200> doc;
doc["sensor"] = "DHT22";
doc["temperature"] = temperature;
doc["humidity"] = humidity;
doc["timestamp"] = millis();
```

Creates a structured JSON object for data transmission:
- **StaticJsonDocument<200>**: Allocates 200 bytes for JSON (adjust if needed)
- **doc["key"] = value**: Adds key-value pairs
- **millis()**: Milliseconds since ESP32 boot (timestamp)

#### 8. JSON Serialization

```cpp
char jsonBuffer[256];
serializeJson(doc, jsonBuffer);
```

Converts JSON object to string format:
- **jsonBuffer**: Character array to hold JSON string
- **serializeJson()**: Converts document to string
- Ready for MQTT publishing or serial transmission

#### 9. Delay Requirement

```cpp
delay(2000);  // Wait 2 seconds
```

**Critical**: DHT22 requires minimum 2-second interval between readings. Reading faster causes errors and "Failed to read" messages.

---

## 📊 JSON Integration

### Basic JSON Structure

The code generates this JSON format:

```json
{
  "sensor": "DHT22",
  "temperature": 23.5,
  "temp_unit": "C",
  "humidity": 65.2,
  "hum_unit": "%",
  "timestamp": 12345678
}
```

### Extended JSON for Multi-Sensor CanSat

Combine DHT22 with other sensors:

```cpp
StaticJsonDocument<512> doc;

// DHT22 data
doc["temperature"] = temperature;
doc["humidity"] = humidity;

// BMP280 data (if integrated)
doc["pressure"] = getPressure();
doc["altitude"] = getAltitude();

// MPU6050 data (if integrated)
doc["accel_x"] = getAccelX();
doc["accel_y"] = getAccelY();
doc["accel_z"] = getAccelZ();

// Mission metadata
doc["mission_id"] = "CANSAT_2025";
doc["timestamp"] = millis();
doc["battery_voltage"] = getBatteryVoltage();
```

### JSON Array for Time Series

For storing multiple readings:

```cpp
StaticJsonDocument<1024> doc;
JsonArray readings = doc.createNestedArray("readings");

for (int i = 0; i < 5; i++) {
  JsonObject reading = readings.createNestedObject();
  reading["time"] = millis();
  reading["temp"] = dht.readTemperature();
  reading["hum"] = dht.readHumidity();
  delay(2000);
}
```

### Calculating JSON Size

Use the [ArduinoJson Assistant](https://arduinojson.org/v6/assistant/):

1. Enter your JSON structure
2. Get recommended buffer size
3. Update `StaticJsonDocument<SIZE>`

**Rule of thumb**: Add 20% to calculated size for safety.

---

## 🌐 MQTT Integration

### Full MQTT Implementation

Replace the main.cpp content with this MQTT-enabled version:

```cpp
#include <Arduino.h>
#include <DHT.h>
#include <Adafruit_Sensor.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <PubSubClient.h>

// WiFi credentials
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// MQTT broker settings
const char* mqtt_server = "192.168.1.100";  // Your MQTT broker IP
const int mqtt_port = 1883;
const char* mqtt_user = "cansat";           // Optional
const char* mqtt_password = "password";     // Optional

// Sensor setup
#define DHTPIN 4
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

// MQTT setup
WiFiClient espClient;
PubSubClient client(espClient);

// Timing
unsigned long lastMsg = 0;
const long interval = 2000;  // 2 seconds

void setupWiFi() {
  delay(10);
  Serial.println();
  Serial.print("Connecting to WiFi: ");
  Serial.println(ssid);
  
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println();
  Serial.println("WiFi connected!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

void reconnectMQTT() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    
    // Create unique client ID
    String clientId = "ESP32_CanSat_";
    clientId += String(random(0xffff), HEX);
    
    // Attempt connection
    if (client.connect(clientId.c_str(), mqtt_user, mqtt_password)) {
      Serial.println("connected!");
      // Subscribe to topics if needed
      // client.subscribe("cansat/commands");
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" retrying in 5 seconds");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  
  setupWiFi();
  client.setServer(mqtt_server, mqtt_port);
  
  Serial.println("DHT22 + MQTT initialized!");
}

void loop() {
  if (!client.connected()) {
    reconnectMQTT();
  }
  client.loop();
  
  unsigned long now = millis();
  if (now - lastMsg > interval) {
    lastMsg = now;
    
    // Read sensor
    float humidity = dht.readHumidity();
    float temperature = dht.readTemperature();
    
    if (isnan(humidity) || isnan(temperature)) {
      Serial.println("Failed to read DHT22!");
      return;
    }
    
    // Create JSON
    StaticJsonDocument<200> doc;
    doc["sensor"] = "DHT22";
    doc["temperature"] = temperature;
    doc["humidity"] = humidity;
    doc["timestamp"] = now;
    
    char jsonBuffer[256];
    serializeJson(doc, jsonBuffer);
    
    // Publish to MQTT
    client.publish("cansat/telemetry", jsonBuffer);
    client.publish("cansat/temperature", String(temperature).c_str());
    client.publish("cansat/humidity", String(humidity).c_str());
    
    // Serial output
    Serial.println(jsonBuffer);
  }
}
```

### MQTT Topics Structure

Organize your telemetry topics:

```
cansat/
├── telemetry          # Full JSON payload
├── temperature        # Individual temperature value
├── humidity           # Individual humidity value
├── sensors/
│   ├── dht22          # DHT22-specific data
│   ├── bmp280         # Pressure/altitude data
│   └── mpu6050        # Motion data
├── status             # System status messages
└── commands           # Control commands (subscribe)
```

### MQTT Broker Setup

#### Option 1: Mosquitto (Recommended)

**Windows**:
```bash
# Download from mosquitto.org
# Run installer
# Start service:
net start mosquitto
```

**Linux/Mac**:
```bash
sudo apt install mosquitto mosquitto-clients
sudo systemctl start mosquitto
```

#### Option 2: CloudMQTT / HiveMQ Cloud

Free cloud MQTT brokers for testing:
- [CloudMQTT](https://www.cloudmqtt.com/)
- [HiveMQ Cloud](https://www.hivemq.com/mqtt-cloud-broker/)

### Testing MQTT

Subscribe to your topics:

```bash
# Subscribe to all CanSat topics
mosquitto_sub -h localhost -t "cansat/#" -v

# Subscribe to specific topic
mosquitto_sub -h localhost -t "cansat/telemetry"
```

Publish test messages:

```bash
mosquitto_pub -h localhost -t "cansat/commands" -m "test"
```

---

## 🧪 Testing & Validation

### Initial Upload and Test

1. **Upload Code**:
   - Click PlatformIO icon → Upload
   - Or press `Ctrl+Alt+U` (Windows/Linux) / `Cmd+Shift+U` (Mac)

2. **Open Serial Monitor**:
   - PlatformIO icon → Monitor
   - Or press `Ctrl+Alt+S`

3. **Expected Output**:
```
DHT22 Sensor initialized!
Starting environmental monitoring...

--- Sensor Data ---
Temperature: 22.5 °C
Humidity: 55.3 %

📡 JSON Output:
{"sensor":"DHT22","temperature":22.5,"temp_unit":"C","humidity":55.3,"hum_unit":"%","timestamp":2143}
-------------------
```

### Physical Testing Methods

#### Test 1: Breath Test (Humidity)
- Exhale gently on sensor
- Humidity should increase by 10-20%
- Should return to normal in 10-30 seconds

#### Test 2: Hand Warmth (Temperature)
- Cup hand around sensor (don't touch)
- Temperature should increase 1-3°C
- Takes 5-10 seconds to respond

#### Test 3: Ice Test (Temperature)
- Place ice cube near sensor (not touching)
- Temperature should decrease
- Tests response to cold

#### Test 4: Altitude Simulation
- If paired with BMP280, change altitude
- Correlate temperature/humidity with altitude
- Useful for CanSat descent simulation

### Validation Checklist

- [ ] Sensor initializes without errors
- [ ] Temperature readings appear reasonable (room temp ~20-25°C)
- [ ] Humidity readings appear reasonable (indoor ~30-60%)
- [ ] No "Failed to read" errors (or only occasional)
- [ ] JSON output is properly formatted
- [ ] Readings update every 2 seconds
- [ ] Physical tests show responsive changes

### Performance Metrics

| Metric | Expected | Action if Failed |
|--------|----------|------------------|
| Read Success Rate | >95% | Check wiring, pull-up resistor |
| Response Time | 2-5 seconds | Normal for DHT22 |
| Temperature Accuracy | ±0.5°C | Calibrate if needed |
| Humidity Accuracy | ±3% | Verify in known environment |

---

## 🚀 CanSat Mission Integration

### Mission Profiles

#### 1. Environmental Monitoring During Descent

**Objective**: Track atmospheric conditions as CanSat descends

```cpp
void loop() {
  float temp = dht.readTemperature();
  float hum = dht.readHumidity();
  float alt = bmp.readAltitude(SEALEVEL_PRESSURE);
  
  StaticJsonDocument<256> doc;
  doc["altitude"] = alt;
  doc["temperature"] = temp;
  doc["humidity"] = hum;
  doc["descent_rate"] = calculateDescentRate();
  
  // Transmit via LoRa/RF
  transmitTelemetry(doc);
}
```

**Applications**:
- Temperature lapse rate measurement
- Humidity profile mapping
- Inversion layer detection

#### 2. Thermal Analysis with Motion

**Objective**: Correlate temperature changes with vibration/motion

```cpp
void loop() {
  // Read DHT22
  float temp = dht.readTemperature();
  
  // Read MPU6050
  float accel = getAccelMagnitude();
  
  // Detect heat from vibrations
  if (accel > VIBRATION_THRESHOLD && temp > baselineTemp + 0.5) {
    Serial.println("Heat signature from vibrations detected!");
  }
}
```

**Applications**:
- Friction heat detection
- Motor/servo thermal monitoring
- Vibration-induced heating analysis

#### 3. Multi-Sensor Weather Station

**Objective**: Complete atmospheric profile

**Sensors Combined**:
- DHT22: Temperature, Humidity
- BMP280: Pressure, Altitude
- UV Sensor: UV Index
- Rain Sensor: Precipitation

```cpp
StaticJsonDocument<512> doc;
doc["temp_dht22"] = dht.readTemperature();
doc["temp_bmp280"] = bmp.readTemperature();
doc["humidity"] = dht.readHumidity();
doc["pressure"] = bmp.readPressure();
doc["altitude"] = bmp.readAltitude();
doc["uv_index"] = readUVIndex();
```

### Data Logging Strategies

#### SD Card Logging

```cpp
#include <SD.h>
#include <SPI.h>

void logToSD(float temp, float hum) {
  File dataFile = SD.open("datalog.csv", FILE_APPEND);
  if (dataFile) {
    dataFile.print(millis());
    dataFile.print(",");
    dataFile.print(temp);
    dataFile.print(",");
    dataFile.println(hum);
    dataFile.close();
  }
}
```

#### Flash Memory Logging

```cpp
#include <Preferences.h>

Preferences preferences;

void setup() {
  preferences.begin("cansat", false);
}

void logToFlash(float temp, float hum) {
  int count = preferences.getInt("count", 0);
  preferences.putFloat(("t" + String(count)).c_str(), temp);
  preferences.putFloat(("h" + String(count)).c_str(), hum);
  preferences.putInt("count", count + 1);
}
```

### Power Optimization

```cpp
#include <esp_sleep.h>

void enterDeepSleep(int seconds) {
  Serial.println("Entering deep sleep...");
  esp_sleep_enable_timer_wakeup(seconds * 1000000);
  esp_deep_sleep_start();
}

void loop() {
  // Read sensor
  float temp = dht.readTemperature();
  float hum = dht.readHumidity();
  
  // Log data
  logData(temp, hum);
  
  // Sleep for 10 seconds
  enterDeepSleep(10);
}
```

**Power Savings**:
- Deep sleep: 10μA (vs 80mA active)
- Read every 10 seconds: ~0.5% battery per hour
- Read every 60 seconds: ~0.1% battery per hour

### Transmission Methods

| Method | Range | Power | Data Rate | Use Case |
|--------|-------|-------|-----------|----------|
| WiFi/MQTT | 100m | High | High | Ground testing |
| LoRa | 10km | Low | Low | Long-range telemetry |
| Bluetooth | 10m | Medium | Medium | Smartphone integration |
| RF 433MHz | 500m | Low | Low | Simple telemetry |

---

## 🔧 Troubleshooting

### Common Issues and Solutions

#### Issue 1: "Failed to read from DHT22!"

**Possible Causes**:
- Loose wiring
- Missing or incorrect pull-up resistor
- Wrong GPIO pin
- Reading too fast

**Solutions**:
1. Check all connections are secure
2. Verify pull-up resistor (4.7kΩ-10kΩ) on DATA line
3. Confirm DHTPIN matches physical connection
4. Ensure 2+ second delay between reads
5. Try different GPIO pin

**Test Code**:
```cpp
void loop() {
  Serial.println("Attempting read...");
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  
  Serial.print("Raw values - H: ");
  Serial.print(h);
  Serial.print(" T: ");
  Serial.println(t);
  
  delay(3000);  // Try longer delay
}
```

#### Issue 2: Inconsistent Readings

**Symptoms**: Values jump erratically, nonsensical readings

**Solutions**:
1. **Power Supply**: Ensure stable 3.3V or 5V
   ```cpp
   // Check voltage with multimeter
   // Should be 3.2-3.4V or 4.8-5.2V
   ```

2. **Capacitor**: Add 100μF capacitor across VCC/GND
   ```
   VCC ──┤├── GND
         100μF
   ```

3. **Averaging**: Take multiple readings
   ```cpp
   float getAverageTemp() {
     float sum = 0;
     int valid = 0;
     for (int i = 0; i < 5; i++) {
       float t = dht.readTemperature();
       if (!isnan(t)) {
         sum += t;
         valid++;
       }
       delay(2100);
     }
     return (valid > 0) ? sum / valid : NAN;
   }
   ```

#### Issue 3: Slow Response Time

**Symptoms**: Sensor doesn't respond quickly to changes

**Explanation**: DHT22 naturally has slow response:
- Temperature: 2-5 seconds
- Humidity: 6-15 seconds

**Optimization**:
```cpp
// Use non-blocking timing
unsigned long lastRead = 0;
const unsigned long READ_INTERVAL = 2000;

void loop() {
  if (millis() - lastRead >= READ_INTERVAL) {
    lastRead = millis();
    readSensor();
  }
  // Do other tasks here without blocking
  handleOtherTasks();
}
```

#### Issue 4: Compilation Errors

**Error**: `DHT.h: No such file or directory`

**Solution**: Install libraries
```bash
pio lib install "DHT sensor library"
pio lib install "Adafruit Unified Sensor"
```

**Error**: `'StaticJsonDocument' was not declared`

**Solution**: Install ArduinoJson
```bash
pio lib install "ArduinoJson"
```

#### Issue 5: WiFi/MQTT Connection Fails

**Symptoms**: Can't connect to WiFi or MQTT broker

**Debug Steps**:
1. **Check credentials**:
   ```cpp
   Serial.println(ssid);
   Serial.println(password);
   Serial.println(mqtt_server);
   ```

2. **Test WiFi separately**:
   ```cpp
   WiFi.begin(ssid, password);
   Serial.println(WiFi.status());  // Should be 3 (WL_CONNECTED)
   ```

3. **Ping MQTT broker**:
   ```bash
   ping 192.168.1.100
   ```

4. **Check broker is running**:
   ```bash
   netstat -an | grep 1883
   ```

### Sensor Health Monitoring

```cpp
struct SensorStats {
  int totalReads = 0;
  int failedReads = 0;
  float successRate = 0.0;
};

SensorStats stats;

void loop() {
  stats.totalReads++;
  
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  
  if (isnan(h) || isnan(t)) {
    stats.failedReads++;
  }
  
  stats.successRate = 100.0 * (stats.totalReads - stats.failedReads) / stats.totalReads;
  
  if (stats.totalReads % 10 == 0) {
    Serial.print("Success rate: ");
    Serial.print(stats.successRate);
    Serial.println("%");
  }
}
```

---

## 🚀 Advanced Features

### 1. Non-Blocking Sensor Reads

```cpp
unsigned long lastRead = 0;
const unsigned long READ_INTERVAL = 2000;

void loop() {
  // Non-blocking timing
  if (millis() - lastRead >= READ_INTERVAL) {
    lastRead = millis();
    
    float h = dht.readHumidity();
    float t = dht.readTemperature();
    
    if (!isnan(h) && !isnan(t)) {
      processSensorData(t, h);
    }
  }
  
  // Other tasks run continuously
  handleCommunication();
  updateDisplay();
  checkButtons();
}
```

### 2. FreeRTOS Task Implementation

```cpp
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

void sensorTask(void *parameter) {
  while (true) {
    float h = dht.readHumidity();
    float t = dht.readTemperature();
    
    if (!isnan(h) && !isnan(t)) {
      // Store in queue or global variable
      xQueueSend(dataQueue, &data, portMAX_DELAY);
    }
    
    vTaskDelay(2000 / portTICK_PERIOD_MS);
  }
}

void setup() {
  // Create sensor task
  xTaskCreatePinnedToCore(
    sensorTask,      // Function
    "SensorTask",    // Name
    4096,            // Stack size
    NULL,            // Parameters
    1,               // Priority
    NULL,            // Handle
    0                // Core
  );
}
```

### 3. Kalman Filter for Smoothing

```cpp
class SimpleKalman {
  private:
    float Q = 0.01;  // Process noise
    float R = 0.5;   // Measurement noise
    float P = 1.0;   // Estimation error
    float K;         // Kalman gain
    float X;         // Estimated value
    
  public:
    SimpleKalman(float initial) { X = initial; }
    
    float update(float measurement) {
      // Prediction
      P = P + Q;
      
      // Update
      K = P / (P + R);
      X = X + K * (measurement - X);
      P = (1 - K) * P;
      
      return X;
    }
};

SimpleKalman tempFilter(25.0);

void loop() {
  float rawTemp = dht.readTemperature();
  float filteredTemp = tempFilter.update(rawTemp);
  
  Serial.print("Raw: "); Serial.print(rawTemp);
  Serial.print(" | Filtered: "); Serial.println(filteredTemp);
}
```

### 4. OTA (Over-The-Air) Updates

```cpp
#include <ArduinoOTA.h>

void setupOTA() {
  ArduinoOTA.setHostname("esp32-cansat");
  ArduinoOTA.setPassword("cansat2025");
  
  ArduinoOTA.onStart([]() {
    Serial.println("OTA Start");
  });
  
  ArduinoOTA.onEnd([]() {
    Serial.println("\nOTA End");
  });
  
  ArduinoOTA.begin();
}

void loop() {
  ArduinoOTA.handle();
  // Rest of code
}
```

### 5. Web Server Dashboard

```cpp
#include <ESPAsyncWebServer.h>

AsyncWebServer server(80);

void setup() {
  // ... WiFi setup ...
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    String html = "<html><body>";
    html += "<h1>CanSat DHT22 Data</h1>";
    html += "<p>Temperature: " + String(dht.readTemperature()) + " °C</p>";
    html += "<p>Humidity: " + String(dht.readHumidity()) + " %</p>";
    html += "</body></html>";
    request->send(200, "text/html", html);
  });
  
  server.begin();
}
```

---

## 📚 Additional Resources

### Documentation
- [DHT22 Datasheet](https://www.sparkfun.com/datasheets/Sensors/Temperature/DHT22.pdf)
- [ESP32 Pinout Reference](https://randomnerdtutorials.com/esp32-pinout-reference-gpios/)
- [ArduinoJson Documentation](https://arduinojson.org/)
- [MQTT Protocol](https://mqtt.org/)

### CanSat Resources
- [CanSat Competition](https://www.cansatcompetition.com/)
- [ESA CanSat](https://www.esa.int/Education/CanSat)

### Community
- [ESP32 Forum](https://www.esp32.com/)
- [Arduino Forum](https://forum.arduino.cc/)
- [PlatformIO Community](https://community.platformio.org/)

---

## 📄 License

This tutorial code is provided as-is for educational purposes. Feel free to use, modify, and distribute for CanSat projects and learning.

---

## 🤝 Contributing

Found an issue or have improvements? Feel free to:
1. Test and validate the code
2. Report issues with detailed error messages
3. Suggest enhancements for CanSat missions
4. Share your mission results!

---

## ✅ Quick Reference Card

### Essential Commands

```bash
# Upload code
pio run -t upload

# Open serial monitor
pio device monitor

# Clean build
pio run -t clean

# Install library
pio lib install "library-name"
```

### Key Code Snippets

```cpp
// Read sensor
float t = dht.readTemperature();
float h = dht.readHumidity();

// Check for errors
if (isnan(t) || isnan(h)) { /* handle error */ }

// Create JSON
StaticJsonDocument<200> doc;
doc["temp"] = t;
doc["hum"] = h;

// Serialize to string
char buffer[256];
serializeJson(doc, buffer);

// Publish MQTT
client.publish("topic", buffer);
```

### Troubleshooting Quick Fixes

| Problem | Quick Fix |
|---------|-----------|
| Failed reads | Check pull-up resistor, verify wiring |
| Compilation error | Install missing libraries |
| WiFi won't connect | Check SSID/password, verify router |
| MQTT fails | Ping broker, check port 1883 |
| Wrong values | Verify DHTTYPE matches sensor |

---

**Happy CanSat Building! 🚀**

*Last updated: November 2, 2025*
