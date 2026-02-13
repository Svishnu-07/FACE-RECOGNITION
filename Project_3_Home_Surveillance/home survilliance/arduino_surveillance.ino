#include <LiquidCrystal.h>

// --- PIN DEFINITIONS ---
const int PIN_PIR = 7;
const int PIN_LOCK = 6;
const int PIN_BUZZER = 5;
// LCD: RS=13, E=12, D4=11, D5=10, D6=9, D7=8
const int rs = 13, en = 12, d4 = 11, d5 = 10, d6 = 9, d7 = 8;
LiquidCrystal lcd(rs, en, d4, d5, d6, d7);

bool motionActive = false;
unsigned long lastMotionTime = 0;
const long motionWindow = 30000; // 30 Seconds valid window after motion

void setup() {
  Serial.begin(9600); // Rx from ESP8266
  Serial.println("DEBUG: System Initialized");
  
  pinMode(PIN_PIR, INPUT);
  pinMode(PIN_LOCK, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  
  digitalWrite(PIN_LOCK, LOW); // Lock initially (Assuming High = Unlock)
  
  lcd.begin(16, 2);
  lcd.print("Home Surveillance");
  delay(2000);
  resetSystem();
}

void loop() {
  // 1. PIR Check (Sets Motion Flag)
  if (digitalRead(PIN_PIR) == HIGH) {
     if (!motionActive) { // Only update UI on new detection
        lcd.setCursor(0, 0);
        lcd.print("Motion Detected ");
        Serial.println("LOG:1"); // Log Motion to Cloud
        Serial.println("DEBUG: PIR Motion Active");
     }
     motionActive = true;
     lastMotionTime = millis();
     delay(500); // Debounce
  }
  
  // Timeout Check
  if (motionActive && (millis() - lastMotionTime > motionWindow)) {
     Serial.println("DEBUG: Motion Timeout");
     motionActive = false;
     resetSystem(); // Clear "Motion Detected" message
  }

  // 2. Receive Commands from ESP
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) Serial.println("DEBUG: Received " + cmd);
    
    if (cmd == "OPEN") {
      if (motionActive) {
        unlockDoor();
      } else {
        Serial.println("DEBUG: Auth Valid but No Motion - Denied");
        lcd.clear();
        lcd.print("Auth OK...");
        lcd.setCursor(0, 1);
        lcd.print("But No Motion!");
        delay(3000);
        resetSystem();
      }
    } else if (cmd == "ALERT") {
      triggerAlarm();
    }
  }
}

void unlockDoor() {
  Serial.println("DEBUG: Unlocking Door");
  lcd.clear();
  lcd.print("Welcome Home!");
  digitalWrite(PIN_LOCK, HIGH); // Unlock
  Serial.println("LOG:2"); // Log Unlock to Cloud
  
  // Happy Tone
  tone(PIN_BUZZER, 1000); delay(100);
  tone(PIN_BUZZER, 1500); delay(100);
  noTone(PIN_BUZZER);
  
  delay(5000); // Keep open for 5s
  resetSystem();
  motionActive = false; // Reset motion flag after successful entry
}

void triggerAlarm() {
  Serial.println("DEBUG: ALARM TRIGGERED");
  lcd.clear();
  lcd.print("STRANGER ALERT!");
  digitalWrite(PIN_LOCK, LOW); // Ensure Locked
  
  // Alarm Tone
  for(int i=0; i<5; i++) {
    tone(PIN_BUZZER, 500); delay(200);
    tone(PIN_BUZZER, 800); delay(200);
  }
  noTone(PIN_BUZZER);
  resetSystem();
}

void resetSystem() {
  Serial.println("DEBUG: System Armed/Reset");
  digitalWrite(PIN_LOCK, LOW); // Lock
  lcd.clear();
  lcd.print("System Armed");
  lcd.setCursor(0, 1);
  lcd.print("Waiting...");
}
