#include <WiFi.h>
#include <PubSubClient.h>
#include "DHTesp.h"

// -------- SENSOR CONFIGURATION --------
#define DHT_PIN 15

DHTesp dhtSensor;

// -------- WIFI CONFIGURATION --------
const char* ssid = "Wokwi-GUEST";
const char* password = "";

// -------- MQTT CONFIGURATION --------
const char* mqttServer = "broker.hivemq.com";
const int mqttPort = 1883;

const char* mqttTopic =
"amrita/ece/project03/temperature";

// -------- NETWORK OBJECTS --------
WiFiClient espClient;
PubSubClient mqttClient(espClient);

// -------- OFFLINE BUFFER --------
#define BUFFER_SIZE 30

struct SensorReading {
  float temperature;
  float humidity;
  int id;
};

SensorReading buffer[BUFFER_SIZE];

int head = 0;
int count = 0;
int readingID = 0;

// -------- TIMERS --------
bool manualOffline = false;
unsigned long lastReadingTime = 0;
unsigned long lastWiFiAttempt = 0;
unsigned long lastMQTTAttempt = 0;

const unsigned long readingInterval = 3000;
const unsigned long reconnectInterval = 5000;


// -------- STORE OFFLINE DATA --------
void storeReading(float temp, float hum) {

  if (count == BUFFER_SIZE) {

    head = (head + 1) % BUFFER_SIZE;
    count--;

    Serial.println("Buffer full! Oldest reading removed.");
  }

  int position = (head + count) % BUFFER_SIZE;

  buffer[position].temperature = temp;
  buffer[position].humidity = hum;
  buffer[position].id = ++readingID;

  count++;

  Serial.print("Reading stored. Buffer size: ");
  Serial.println(count);
}


// -------- WIFI CONNECTION --------
void connectWiFi() {

  if (manualOffline) {
    return;
  }

  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  if (millis() - lastWiFiAttempt >= reconnectInterval) {

    lastWiFiAttempt = millis();

    Serial.println("Reconnecting to WiFi...");

    WiFi.reconnect();
  }
}


// -------- MQTT CONNECTION --------
void connectMQTT() {

  if (WiFi.status() != WL_CONNECTED) {
    return;
  }

  if (mqttClient.connected()) {
    return;
  }

  if (millis() - lastMQTTAttempt >= reconnectInterval) {

    lastMQTTAttempt = millis();

    Serial.println("Connecting to MQTT...");

    char clientID[40];

    snprintf(clientID, sizeof(clientID),
             "ESP32-Project03-%08X",
             (uint32_t)ESP.getEfuseMac());

    if (mqttClient.connect(clientID)) {

      Serial.println("MQTT Connected!");

    } else {

      Serial.print("MQTT Failed. State: ");
      Serial.println(mqttClient.state());
    }
  }
}


// -------- READ SENSOR --------
void readSensor() {

  TempAndHumidity data =
  dhtSensor.getTempAndHumidity();

  if (isnan(data.temperature) ||
      isnan(data.humidity)) {

    Serial.println("DHT22 reading failed!");
    return;
  }

  Serial.println("\n----- SENSOR DATA -----");

  Serial.print("Temperature: ");
  Serial.print(data.temperature);
  Serial.println(" C");

  Serial.print("Humidity: ");
  Serial.print(data.humidity);
  Serial.println(" %");

  storeReading(data.temperature, data.humidity);
}


// -------- PUBLISH BUFFERED DATA --------
void publishData() {

  if (!mqttClient.connected() || count == 0) {
    return;
  }

  SensorReading data = buffer[head];

  char payload[120];

  snprintf(payload, sizeof(payload),
    "{\"id\":%d,\"temperature\":%.2f,\"humidity\":%.2f}",
    data.id,
    data.temperature,
    data.humidity
  );

  if (mqttClient.publish(mqttTopic, payload)) {

    Serial.print("MQTT DATA SENT: ");
    Serial.println(payload);

    head = (head + 1) % BUFFER_SIZE;
    count--;

    Serial.print("Remaining buffered readings: ");
    Serial.println(count);

  } else {

    Serial.println("Publish failed. Reading retained.");
  }
}
// -------- NETWORK TEST COMMANDS --------
void handleSerialCommands() {

  if (Serial.available()) {

    String command = Serial.readStringUntil('\n');

    command.trim();
    command.toUpperCase();

    if (command == "OFF") {

      manualOffline = true;

      mqttClient.disconnect();
      WiFi.disconnect(false, false);

      Serial.println("WiFi DISCONNECTED!");
      Serial.println("Offline buffering started.");

    }

    else if (command == "ON") {

      manualOffline = false;

      Serial.println("Reconnecting to WiFi...");

      WiFi.mode(WIFI_STA);
      WiFi.begin(ssid, password, 6);

      lastWiFiAttempt = millis();
    }
  }
}


// -------- SETUP --------
void setup() {

  Serial.begin(115200);

  Serial.println("\n==========================");
  Serial.println("SMART IOT MONITORING SYSTEM");
  Serial.println("==========================");

  // Initialize sensor
  dhtSensor.setup(DHT_PIN, DHTesp::DHT22);

  // Initialize WiFi
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password, 6);

  lastWiFiAttempt = millis();

  // Initialize MQTT
  mqttClient.setServer(mqttServer, mqttPort);
  mqttClient.setBufferSize(256);
  mqttClient.setKeepAlive(30);

  Serial.println("System initialized!");
  Serial.println("Connecting to WiFi...");
}


 // -------- MAIN LOOP --------
 void loop() {

  // Read commands from Serial Monitor
  handleSerialCommands();

  // Check WiFi connection
  connectWiFi();

  // Check MQTT connection
  connectMQTT();

  // Maintain MQTT connection
  if (mqttClient.connected()) {
    mqttClient.loop();
  }

  // Read sensor periodically
  if (millis() - lastReadingTime >= readingInterval) {

    lastReadingTime = millis();

    readSensor();
  }

  // Publish stored readings
  publishData();
}
