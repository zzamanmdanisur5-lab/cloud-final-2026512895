#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include "DHT.h"
#include "time.h"

#define DHTPIN 10
#define DHTTYPE DHT22

const char* ssid = "Wokwi-GUEST";
const char* password = "";

// Azure IoT Hub MQTT Details
const char* iothubHost = "zzaman-iot-hub.device.azure-devices.net";
const int mqttPort = 8883;
const char* deviceId = "s08-2026512895";
const char* sasToken = "YOUR_SAS_TOKEN"
// MQTT Username & Topic
String mqttUsername = String(iothubHost) + "/" + String(deviceId) + "/?api-version=2021-04-12";
String mqttTopic = "devices/" + String(deviceId) + "/messages/events/$.ct=application%2Fjson&$.ce=utf-8";

DHT dht(DHTPIN, DHTTYPE);
WiFiClientSecure espClient;
PubSubClient mqttClient(espClient);

unsigned long lastSendTime = 0;
const unsigned long sendInterval = 30000; // 30 seconds interval

String getISOTime() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    return "2026-12-12T12:00:00Z";
  }
  char buf[30];
  strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &timeinfo);
  return String(buf);
}

void connectMQTT() {
  while (!mqttClient.connected()) {
    Serial.print("Connecting to Azure IoT Hub via MQTT...");
    if (mqttClient.connect(deviceId, mqttUsername.c_str(), sasToken)) {
      Serial.println(" Connected!");
    } else {
      Serial.print(" Failed, rc=");
      Serial.print(mqttClient.state());
      Serial.println(" retrying in 5 seconds...");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  dht.begin();

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected!");

  configTime(0, 0, "pool.ntp.org");

  espClient.setInsecure();
  mqttClient.setServer(iothubHost, mqttPort);
  mqttClient.setBufferSize(512);

  connectMQTT();
}

void loop() {
  // Reconnect ONLY when connection drops
  if (!mqttClient.connected()) {
    connectMQTT();
  }
  mqttClient.loop();

  unsigned long now = millis();
  if (now - lastSendTime >= sendInterval || lastSendTime == 0) {
    lastSendTime = now;

    float humidity = dht.readHumidity();
    float temperature = dht.readTemperature();

    if (isnan(humidity) || isnan(temperature)) {
      Serial.println("Failed to read from DHT22 sensor!");
      return;
    }

    String payload = "{\"deviceId\":\"" + String(deviceId) + "\","
                     "\"scenario\":\"S08\","
                     "\"temperature\":" + String(temperature, 2) + ","
                     "\"humidity\":" + String(humidity, 2) + ","
                     "\"timestamp\":\"" + getISOTime() + "\"}";

    Serial.println("Publishing MQTT: " + payload);
    if (mqttClient.publish(mqttTopic.c_str(), payload.c_str())) {
      Serial.println("Success! Telemetry sent over MQTT.");
    } else {
      Serial.println("MQTT Publish failed!");
    }
  }
}