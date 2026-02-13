#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClient.h>

// --- CONFIGURATION ---
const char* ssid = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";
const char* apiKey = "6XKXC8APYL8D0WIX"; // ThingSpeak Write API Key
const char* readApiKey = ""; // LEAVE EMPTY if Public, or Paste Read Key if Private
const char* channelID = "3206109";
// ---------------------

unsigned long lastPollTime = 0;
const long pollInterval = 16000; // 16 seconds (ThingSpeak limit is 15s)

void setup() {
  Serial.begin(9600); // Communication with Arduino
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
}

void loop() {
  // 1. Poll ThingSpeak for Auth Status (Field 1)
  if (millis() - lastPollTime > pollInterval) {
    checkAuthStatus();
    lastPollTime = millis();
  }
  
  // 2. Listen for VOTE data from Arduino to Upload (Field 2)
  if (Serial.available()) {
    String data = Serial.readStringUntil('\n');
    data.trim();
    if (data.startsWith("VOTE:")) {
      String voteVal = data.substring(5);
      uploadVote(voteVal);
    }
  }
}

void checkAuthStatus() {
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClient client;
    HTTPClient http;
    
    // Read last 2 entries as requested
    String url = "http://api.thingspeak.com/channels/" + String(channelID) + "/feeds.json?results=2";
    
    http.begin(client, url);
    int httpCode = http.GET();
    
    if (httpCode > 0) {
      String payload = http.getString();
      // Simple parsing for "field1":"1" or "field1":"0"
      // Note: This is a basic check.
      if (payload.indexOf("\"field1\":\"1\"") > 0) {
        Serial.print('1'); // Send Unlock to Arduino
      } else if (payload.indexOf("\"field1\":\"0\"") > 0) {
        Serial.print('0'); // Send Lock to Arduino
      }
    }
    http.end();
  }
}

void uploadVote(String vote) {
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClient client;
    HTTPClient http;
    
    // Upload to Field 2
    String url = "http://api.thingspeak.com/update?api_key=" + String(apiKey) + "&field2=" + vote;
    
    http.begin(client, url);
    http.GET();
    http.end();
  }
}
