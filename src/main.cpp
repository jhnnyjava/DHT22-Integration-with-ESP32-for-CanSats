/*
 * DHT22 Integration with ESP32 for CanSats
 * See README.md for detailed documentation
 */

#include <Arduino.h>
#include <DHT.h>
#include <Adafruit_Sensor.h>
#include <ArduinoJson.h>

#define DHTPIN 4
#define DHTTYPE DHT22

DHT dht(DHTPIN, DHTTYPE);


void setup() {
  Serial.begin(115200);
  dht.begin();
  Serial.println("DHT22 Sensor initialized!");
  Serial.println("Starting environmental monitoring...");
}


void loop() {
  // Read sensor data
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();
  
  // Check for read errors
  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("❌ Failed to read from DHT22 sensor!");
    return;
  }
  
  // Display readings
  Serial.println("\n--- Sensor Data ---");
  Serial.print("Temperature: "); Serial.print(temperature); Serial.println(" °C");
  Serial.print("Humidity: "); Serial.print(humidity); Serial.println(" %");
  
  // Create JSON document
  StaticJsonDocument<200> doc;
  doc["sensor"] = "DHT22";
  doc["temperature"] = temperature;
  doc["temp_unit"] = "C";
  doc["humidity"] = humidity;
  doc["hum_unit"] = "%";
  doc["timestamp"] = millis();
  
  // Serialize and print JSON
  char jsonBuffer[256];
  serializeJson(doc, jsonBuffer);
  Serial.println("\n📡 JSON Output:");
  Serial.println(jsonBuffer);
  
  // MQTT publish (uncomment when configured)
  // client.publish("cansat/telemetry", jsonBuffer);
  
  Serial.println("-------------------");
  
  delay(2000);  // DHT22 requires minimum 2 second delay
}
