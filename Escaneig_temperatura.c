/*
MicroPython IoT Weather Station Example for Wokwi.com

To view the data:

1. Go to http://www.hivemq.com/demos/websocket-client/
2. Click "Connect"
3. Under Subscriptions, click "Add New Topic Subscription"
4. In the Topic field, type "wokwi-weather" then click "Subscribe"

Now click on the DHT22 sensor in the simulation,
change the temperature/humidity, and you should see
the message appear on the MQTT Broker, in the "Messages" pane.

Copyright (C) 2022, Uri Shaked

https://wokwi.com/arduino/projects/322577683855704658
*/

#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <DHT.h>

// MQTT Server Parameters
const char* MQTT_CLIENT_ID = "esp32-weather-demo";
const char* MQTT_BROKER    = "broker.mqttdashboard.com";
const char* MQTT_USER      = "";
const char* MQTT_PASSWORD  = "";
const char* MQTT_TOPIC     = "wokwi-weather";

// WiFi credentials
const char* ssid = "Wokwi-GUEST";
const char* password = "";

// DHT Sensor
#define DHT_PIN 15
#define DHT_TYPE DHT22
DHT dht(DHT_PIN, DHT_TYPE);

// WiFi and MQTT clients
WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

String prevWeather = "";

void connectToWiFi() {
  Serial.print("Connecting to WiFi");
  WiFi.begin(ssid, password);
  
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(100);
  }
  Serial.println(" Connected!");
}

void connectToMQTT() {
  Serial.print("Connecting to MQTT server... ");
  mqttClient.setServer(MQTT_BROKER, 1883);
  
  while (!mqttClient.connected()) {
    if (mqttClient.connect(MQTT_CLIENT_ID, MQTT_USER, MQTT_PASSWORD)) {
      Serial.println("Connected!");
    } else {
      Serial.print("Failed, rc=");
      Serial.print(mqttClient.state());
      Serial.println(" retrying in 5 seconds");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  
  // Initialize DHT sensor
  dht.begin();
  
  // Connect to WiFi
  connectToWiFi();
  
  // Connect to MQTT
  connectToMQTT();
}

void loop() {
  // Maintain MQTT connection
  if (!mqttClient.connected()) {
    connectToMQTT();
  }
  mqttClient.loop();

  Serial.print("Measuring weather conditions... ");
  
  // Read temperature and humidity
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();
  
  // Check if any reads failed
  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("Failed to read from DHT sensor!");
    delay(2000);
    return;
  }

  // Create JSON document
  DynamicJsonDocument doc(1024);
  doc["temp"] = temperature;
  doc["humidity"] = humidity;
  
  // Serialize JSON to string
  String message;
  serializeJson(doc, message);
  
  if (message != prevWeather) {
    Serial.println("Updated!");
    Serial.print("Reporting to MQTT topic ");
    Serial.print(MQTT_TOPIC);
    Serial.print(": ");
    Serial.println(message);
    
    // Publish to MQTT
    mqttClient.publish(MQTT_TOPIC, message.c_str());
    prevWeather = message;
  } else {
    Serial.println("No change");
  }
  
  delay(1000);
}
