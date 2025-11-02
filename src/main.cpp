/*
 * DHT22 Integration with ESP32 for CanSats
 * This code reads temperature and humidity data from DHT22 sensor
 * Formats the data as JSON and prepares it for MQTT transmission
 * See README.md for detailed documentation
 */

// ============================================================================
// INCLUDE LIBRARIES - Import necessary libraries for our program
// ============================================================================

#include <Arduino.h>           // Includes the core Arduino framework functions
                               // This gives us access to Serial, pinMode, delay, etc.
                               // Required for ESP32 to work with PlatformIO

#include <DHT.h>               // Includes the DHT sensor library
                               // This library handles all communication with DHT22
                               // Manages the single-wire protocol and timing

#include <Adafruit_Sensor.h>   // Includes Adafruit's unified sensor library
                               // Provides a standard interface for various sensors
                               // Allows DHT to work with other Adafruit sensors

#include <ArduinoJson.h>       // Includes the JSON library for data formatting
                               // Lets us create structured JSON data
                               // Essential for sending organized telemetry data

// ============================================================================
// DEFINE CONSTANTS - Set up pin numbers and sensor type
// ============================================================================

#define DHTPIN 4               // Sets GPIO pin 4 as the data pin for DHT22
                               // This is where the sensor's DATA line connects
                               // You can change this to any available GPIO pin

#define DHTTYPE DHT22          // Specifies we're using a DHT22 sensor
                               // Change to DHT11 if you have that model instead
                               // This tells the library which protocol to use

// ============================================================================
// CREATE SENSOR OBJECT - Initialize the DHT sensor
// ============================================================================

DHT dht(DHTPIN, DHTTYPE);      // Creates a DHT object named "dht"
                               // First parameter: which pin to use (GPIO 4)
                               // Second parameter: which sensor type (DHT22)
                               // This object will be used to read sensor data


// ============================================================================
// SETUP FUNCTION - Runs once when ESP32 starts or resets
// ============================================================================

void setup() {                 // setup() function runs one time at startup
                               // Used to initialize hardware and settings
                               // Everything here executes before loop() starts
  
  Serial.begin(115200);        // Starts serial communication at 115200 bits per second
                               // This allows us to send data to the computer
                               // 115200 is a fast baud rate good for debugging
                               // You'll see output in the Serial Monitor
  
  dht.begin();                 // Initializes the DHT22 sensor
                               // Sets up the communication protocol
                               // Prepares the sensor for taking readings
                               // Must be called before reading sensor data
  
  Serial.println("DHT22 Sensor initialized!");     
                               // Prints a message to Serial Monitor
                               // "println" adds a new line after the text
                               // Confirms the sensor setup is complete
  
  Serial.println("Starting environmental monitoring...");
                               // Prints another status message
                               // Lets us know the program is ready to read data
                               // Helpful for debugging and monitoring
  
}                              // End of setup() function
                               // Program now moves to loop() function


// ============================================================================
// LOOP FUNCTION - Runs repeatedly after setup() completes
// ============================================================================

void loop() {                  // loop() function runs continuously forever
                               // All code inside repeats over and over
                               // This is where the main program logic goes
  
  // --------------------------------------------------------------------------
  // STEP 1: Read sensor data
  // --------------------------------------------------------------------------
  
  float humidity = dht.readHumidity();     
                               // Reads humidity from DHT22 sensor
                               // Returns a floating-point number (decimal)
                               // Value is in percentage (0.0 to 100.0%)
                               // Stores result in variable named "humidity"
  
  float temperature = dht.readTemperature();  
                               // Reads temperature from DHT22 sensor
                               // Returns a floating-point number (decimal)
                               // Value is in Celsius by default
                               // Stores result in variable named "temperature"
                               // Use dht.readTemperature(true) for Fahrenheit
  
  // --------------------------------------------------------------------------
  // STEP 2: Check if sensor reading failed
  // --------------------------------------------------------------------------
  
  if (isnan(humidity) || isnan(temperature)) {
                               // isnan() checks if value is "Not a Number"
                               // Returns true if the sensor read failed
                               // || means "OR" - true if either value failed
                               // Failed reads can happen due to bad wiring
    
    Serial.println("❌ Failed to read from DHT22 sensor!");
                               // Prints error message to Serial Monitor
                               // The ❌ symbol makes it easy to spot errors
                               // Helps with troubleshooting connection issues
    
    return;                    // Exits the loop() function immediately
                               // Skips the rest of the code below
                               // Will start loop() again from the beginning
                               // Prevents printing invalid data
  }
  
  // --------------------------------------------------------------------------
  // STEP 3: Display sensor readings on Serial Monitor
  // --------------------------------------------------------------------------
  
  Serial.println("\n--- Sensor Data ---");
                               // Prints a header line for organization
                               // \n creates a blank line before the text
                               // --- marks the section visually
                               // Makes output easier to read
  
  Serial.print("Temperature: ");         
                               // Prints text WITHOUT a new line
                               // print() keeps cursor on same line
                               // This will be followed by the temperature value
  
  Serial.print(temperature);   // Prints the actual temperature number
                               // Converts float to text automatically
                               // Shows the value we read from sensor
  
  Serial.println(" °C");       // Prints the unit and moves to new line
                               // °C indicates Celsius temperature scale
                               // println() adds new line at the end
  
  Serial.print("Humidity: ");  // Prints "Humidity: " on a new line
                               // Prepares to show the humidity value
                               // Same pattern as temperature above
  
  Serial.print(humidity);      // Prints the actual humidity number
                               // Shows the percentage we read from sensor
                               // Decimal number like 55.3
  
  Serial.println(" %");        // Prints percentage symbol and new line
                               // Completes the humidity reading display
                               // % indicates it's a percentage value
  
  // --------------------------------------------------------------------------
  // STEP 4: Create JSON document for structured data
  // --------------------------------------------------------------------------
  
  StaticJsonDocument<200> doc; // Creates a JSON document with 200 bytes capacity
                               // StaticJsonDocument allocates memory on stack
                               // <200> means 200 bytes of storage space
                               // Adjust size if adding more data fields
                               // "doc" is the name of our JSON document
  
  doc["sensor"] = "DHT22";     // Adds a key-value pair to JSON
                               // Key: "sensor", Value: "DHT22"
                               // Identifies which sensor the data comes from
                               // Useful when combining multiple sensors
  
  doc["temperature"] = temperature;  
                               // Adds temperature value to JSON document
                               // Key: "temperature"
                               // Value: the temperature we read earlier
                               // Stores it in the JSON structure
  
  doc["temp_unit"] = "C";      // Specifies temperature unit
                               // Key: "temp_unit", Value: "C" for Celsius
                               // Helps receiver know what scale we're using
                               // Change to "F" if using Fahrenheit
  
  doc["humidity"] = humidity;  // Adds humidity value to JSON document
                               // Key: "humidity"
                               // Value: the humidity percentage we read
                               // Stores it in the JSON structure
  
  doc["hum_unit"] = "%";       // Specifies humidity unit
                               // Key: "hum_unit", Value: "%"
                               // Indicates the value is a percentage
                               // Standard unit for relative humidity
  
  doc["timestamp"] = millis(); // Adds timestamp to JSON document
                               // millis() returns milliseconds since ESP32 started
                               // Useful for tracking when data was collected
                               // Helps synchronize multiple readings
  
  // --------------------------------------------------------------------------
  // STEP 5: Convert JSON document to text string
  // --------------------------------------------------------------------------
  
  char jsonBuffer[256];        // Creates a character array (string buffer)
                               // Size is 256 characters (bytes)
                               // Will hold the JSON text
                               // Must be large enough for all JSON data
  
  serializeJson(doc, jsonBuffer);  
                               // Converts JSON document to text format
                               // Takes "doc" and puts text into "jsonBuffer"
                               // Creates properly formatted JSON string
                               // Result: {"sensor":"DHT22","temperature":22.5,...}
  
  Serial.println("\n📡 JSON Output:");
                               // Prints header for JSON section
                               // \n creates blank line before
                               // 📡 emoji indicates data transmission format
                               // Makes it clear what follows is JSON
  
  Serial.println(jsonBuffer);  // Prints the complete JSON string
                               // Shows the formatted data ready for transmission
                               // This is what would be sent via MQTT
                               // Easy to copy and use in other applications
  
  // --------------------------------------------------------------------------
  // STEP 6: MQTT Publishing (ready to use when configured)
  // --------------------------------------------------------------------------
  
  // client.publish("cansat/telemetry", jsonBuffer);
                               // This line is commented out (inactive)
                               // Remove the // to activate MQTT publishing
                               // "cansat/telemetry" is the MQTT topic name
                               // jsonBuffer contains the data to send
                               // See README.md for MQTT setup instructions
  
  Serial.println("-------------------");
                               // Prints a separator line
                               // Visually separates each reading cycle
                               // Makes Serial Monitor output easier to read
  
  // --------------------------------------------------------------------------
  // STEP 7: Wait before taking next reading
  // --------------------------------------------------------------------------
  
  delay(2000);                 // Pauses program for 2000 milliseconds (2 seconds)
                               // DHT22 requires minimum 2 seconds between reads
                               // Reading faster causes errors
                               // Without delay, sensor won't have time to measure
                               // After delay, loop() starts again from the top
  
}                              // End of loop() function
                               // Program jumps back to start of loop()
                               // This cycle repeats forever until power off
