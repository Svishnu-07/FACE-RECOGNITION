#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266HTTPClient.h>

// --- CONFIGURATION ---
const char* ssid = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";
String thingSpeakApiKey = "0R1DI0GVVU0HE64M"; // ThingSpeak Write API Key
// ---------------------

ESP8266WebServer server(80);

void setup() {
  Serial.begin(9600); // Communication with Arduino
  
  WiFi.begin(ssid, password);
  
  // Wait for connection
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
  
  // Define routes
  server.on("/", handleRoot);
  server.on("/1", handleAuthorized); // Authorized
  server.on("/0", handleUnauthorized); // Unauthorized
  
  server.begin();
}

void loop() {
  server.handleClient();
}

void handleRoot() {
  server.send(200, "text/plain", "ESP8266 Face Auth Bridge Ready");
}

void handleAuthorized() {
  Serial.write('1'); // Send '1' to Arduino (LED ON, LCD Authorized)
  sendToThingSpeak(1);
  server.send(200, "text/plain", "Authorized: Sent 1 to Arduino & Cloud");
}

void handleUnauthorized() {
  Serial.write('0'); // Send '0' to Arduino (LED OFF, LCD Unauthorized)
  sendToThingSpeak(0);
  server.send(200, "text/plain", "Unauthorized: Sent 0 to Arduino & Cloud");
}

void sendToThingSpeak(int value) {
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClient client;
    HTTPClient http;
    
    // Construct URL: http://api.thingspeak.com/update?api_key=KEY&field1=VALUE
    String url = "http://api.thingspeak.com/update?api_key=" + thingSpeakApiKey + "&field1=" + String(value);
    
    http.begin(client, url);
    int httpCode = http.GET();
    http.end();
  }
}
