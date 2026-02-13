#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClient.h>

// --- CONFIGURATION ---
const char* ssid = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";
// const char* apiKey = "V3KXLYPQ35GNTB48"; // Read API Key (Not needed if public, but good practice)
const char* channelID = "3215050";
// ---------------------

unsigned long lastPollTime = 0;
const long pollInterval = 16000; // 16s

const char* readApiKey = "5UO4CL6GDAMV010Q";
const char* writeApiKey = "UPI1KHO101JR0OSI"; // Write Key for uploading Logs

void setup() {
  Serial.begin(9600);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
}

void loop() {
  // 1. Poll Cloud for Commands (Downlink)
  if (millis() - lastPollTime > pollInterval) {
    checkAuthStatus();
    lastPollTime = millis();
  }
  
  // 2. Listen to Arduino for Logs (Uplink)
  if (Serial.available()) {
    String msg = Serial.readStringUntil('\n');
    msg.trim();
    if (msg.startsWith("LOG:")) {
      String val = msg.substring(4);
      uploadLog(val);
    }
  }
}

void checkAuthStatus() {
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClient client;
    HTTPClient http;
    String url = "http://api.thingspeak.com/channels/" + String(channelID) + "/feeds.json?api_key=" + String(readApiKey) + "&results=1";
    http.begin(client, url);
    int httpCode = http.GET();
    if (httpCode > 0) {
      String payload = http.getString();
      if (payload.indexOf("\"field1\":\"1\"") > 0) Serial.println("OPEN");
      else if (payload.indexOf("\"field1\":\"0\"") > 0) Serial.println("ALERT");
    }
    http.end();
  }
}

void uploadLog(String val) {
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClient client;
    HTTPClient http;
    String url = "http://api.thingspeak.com/update?api_key=" + String(writeApiKey) + "&field2=" + val;
    http.begin(client, url);
    http.GET();
    http.end();
  }
}
