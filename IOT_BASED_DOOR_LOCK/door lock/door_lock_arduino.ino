#include <LiquidCrystal.h>

// Initialize the library with the numbers of the interface pins
// LCD Pins: RS=13, EN=12, D4=11, D5=10, D6=9, D7=8
LiquidCrystal lcd(13, 12, 11, 10, 9, 8);

const int buzzerPin = 7;     // Buzzer on Pin 7
const int ledPin = LED_BUILTIN; // Built-in LED

void setup() {
  Serial.begin(9600);
  
  // Initialize LCD
  lcd.begin(16, 2);
  lcd.print("System Ready");
  
  // Initialize Pins
  pinMode(buzzerPin, OUTPUT);
  pinMode(ledPin, OUTPUT);
  
  digitalWrite(ledPin, LOW);
  digitalWrite(buzzerPin, LOW);
}

void loop() {
  if (Serial.available() > 0) {
    char data = Serial.read();
    
    if (data == '1') {
      // Authorized Case
      accessGranted();
    } 
    else if (data == '0') {
      // Unauthorized Case
      accessDenied();
    }
  }
}

void accessGranted() {
  digitalWrite(ledPin, HIGH); 
  
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Authorized");
  lcd.setCursor(0, 1);
  lcd.print("Access Granted");
  
  // Short beep for success
  digitalWrite(buzzerPin, HIGH);
  delay(200);
  digitalWrite(buzzerPin, LOW);
  
  // Keep LED on for a bit or until next command? 
  // For now, we leave it, the next '0' will turn it off.
}

void accessDenied() {
  digitalWrite(ledPin, LOW);
  
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Unauthorized");
  lcd.setCursor(0, 1);
  lcd.print("Access Denied");
  
  // Long beep for failure
  digitalWrite(buzzerPin, HIGH);
  delay(1000); // 1 second alarm
  digitalWrite(buzzerPin, LOW);
}
