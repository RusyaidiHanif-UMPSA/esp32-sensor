#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>

// -------- WiFi --------
const char* ssid = "Galaxy A53";
const char* password = "12345678";

// -------- Google Script URL --------
const char* scriptURL = "https://script.google.com/macros/s/AKfycbyPLH977L06EumBlQX8AxCykqrhUBXusfOQepzny6-iDkPdXUmQdtxZTKUOPODh5rQ/exec";

// -------- BME280 --------
Adafruit_BME280 bme;

// -------- HC-SR04 Pins --------
const int trigPin = 13;
const int echoPin = 12;

// -------- Timer (send every 60 sec) --------
unsigned long sendInterval = 60000;
unsigned long previousMillis = 0;

void setup() {
  Serial.begin(115200);

  // Init BME280
  if (!bme.begin(0x76)) {
    Serial.println("ERROR: BME280 NOT FOUND!");
    while (1);
  }

  // HC-SR04 pins
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  // WiFi connect
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected.");
}

float readDistanceCM() {
  // Send trigger pulse
  digitalWrite(trigPin, LOW);
  delayMicroseconds(5);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // Echo timeout 30ms → avoids freezing
  long duration = pulseIn(echoPin, HIGH, 30000);

  if (duration == 0) {
    Serial.println("HC-SR04 timeout → No echo");
    return 0.0;
  }

  float distance = duration * 0.0343 / 2.0;
  return distance;
}

void loop() {
  unsigned long currentMillis = millis();

  if (currentMillis - previousMillis >= sendInterval) {
    previousMillis = currentMillis;

    // ----- Read BME280 -----
    float temperature = bme.readTemperature();
    float humidity = bme.readHumidity();
    float pressure = bme.readPressure() / 100.0F;

    // ----- Read Ultrasonic -----
    float distance = readDistanceCM();

    // Debug info
    Serial.println("----- SENSOR DATA -----");
    Serial.printf("Temperature: %.1f °C\n", temperature);
    Serial.printf("Humidity: %.1f %%\n", humidity);
    Serial.printf("Pressure: %.1f hPa\n", pressure);
    Serial.printf("Distance: %.1f cm\n", distance);

    // Send to Google Sheets
    sendDataToGoogleSheets(temperature, humidity, pressure, distance);
  }
}

void sendDataToGoogleSheets(float temp, float hum, float pres, float dist) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi not connected.");
    return;
  }

  HTTPClient http;
  http.begin(scriptURL);
  http.addHeader("Content-Type", "application/json");

  // Format all values to 1 decimal place
  StaticJsonDocument<300> doc;
  doc["temperature"] = String(temp, 1);
  doc["humidity"] = String(hum, 1);
  doc["pressure"] = String(pres, 1);
  doc["distance"] = String(dist, 1);

  String jsonString;
  serializeJson(doc, jsonString);

  Serial.print("Sending JSON → ");
  Serial.println(jsonString);

  int httpResponseCode = http.POST(jsonString);

  if (httpResponseCode > 0) {
    Serial.print("Response code: ");
    Serial.println(httpResponseCode);
    Serial.println(http.getString());
  } else {
    Serial.print("POST error: ");
    Serial.println(httpResponseCode);
  }

  http.end();
}
