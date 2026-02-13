#include <LiquidCrystal.h>
#include <SoftwareSerial.h>
#include <Adafruit_Fingerprint.h>
#include <Keypad.h>

// --- PIN DEFINITIONS ---
const int PIN_BUZZER = 4;
// LCD: RS, E, D4, D5, D6, D7 -> 13, 12, 11, 10, 9, 8
const int rs = 13, en = 12, d4 = 11, d5 = 10, d6 = 9, d7 = 8;
LiquidCrystal lcd(rs, en, d4, d5, d6, d7);

// Fingerprint: RX, TX (Moved to 2, 3)
SoftwareSerial mySerial(2, 3);
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&mySerial);

// Keypad Setup
const byte ROWS = 4; 
const byte COLS = 4; 
char hexaKeys[ROWS][COLS] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};
byte rowPins[ROWS] = {5, 6, 7, A0}; 
byte colPins[COLS] = {A1, A2, A3, A4}; 
Keypad customKeypad = Keypad(makeKeymap(hexaKeys), rowPins, colPins, ROWS, COLS);

bool faceAuthorized = false;
bool fingerAuthorized = false;


void setup() {
  Serial.begin(9600); 
  Serial.println("DEBUG: System Init");
  
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(LED_BUILTIN, OUTPUT);
  
  lcd.begin(16, 2);
  lcd.print("Voting System");
  delay(1000);

  finger.begin(57600);
  if (finger.verifyPassword()) {
    lcd.clear();
    lcd.print("Sensor Found");
    Serial.println("DEBUG: Fingerprint Sensor Found");
  } else {
    lcd.clear();
    lcd.print("Sensor Error");
    Serial.println("DEBUG: Fingerprint Sensor Error");
    while (1) { delay(1); }
  }
  
  delay(1000);
  resetSystem();
}

void loop() {
  // 1. Check Face Auth
  if (Serial.available()) {
    char cmd = Serial.read();
    if (cmd == '1') {
      Serial.println("DEBUG: Face Verified");
      faceAuthorized = true;
      lcd.clear();
      lcd.print("Face Verified");
      lcd.setCursor(0, 1);
      lcd.print("Place Finger");
      beep(100);
    } else if (cmd == '0') {
      Serial.println("DEBUG: Face Rejected");
      faceAuthorized = false;
      lcd.clear();
      lcd.print("Face Invalid");
      beep(1000);
      delay(2000);
      resetSystem();
    }
  }

  // 2. Check Fingerprint (Only if Face Authorized)
  if (faceAuthorized && !fingerAuthorized) {
    int fingerID = getFingerprintIDez();
    if (fingerID != -1) {
      Serial.print("DEBUG: Fingerprint Verified ID: ");
      Serial.println(fingerID);
      fingerAuthorized = true;
      lcd.clear();
      lcd.print("Verified!");
      lcd.setCursor(0, 1);
      lcd.print("Vote: 1,2,3,4");
      successBeep();
    }
  }

  // 3. Voting (Only if Finger Authorized)
  if (fingerAuthorized) {
    char customKey = customKeypad.getKey();
    if (customKey) {
      if (customKey == '1' || customKey == '2' || customKey == '3' || customKey == '4') {
        // Send Vote to Python via Serial (Hidden from LCD)
        Serial.print("VOTE:");
        Serial.println(customKey);
        
        Serial.print("DEBUG: Vote Cast: ");
        Serial.println(customKey);
        
        lcd.clear();
        lcd.print("  Thanks for  ");
        lcd.setCursor(0, 1);
        lcd.print("    Voting    ");
        
        successBeep();
        delay(2000);
        resetSystem();
      } else {
         // Invalid key for voting
         Serial.println("DEBUG: Invalid Key Pressed");
         beep(50); 
      }
    }
  }
}

void resetSystem() {
  Serial.println("DEBUG: System Reset - Waiting for Face");
  faceAuthorized = false;
  fingerAuthorized = false;
  digitalWrite(LED_BUILTIN, LOW);
  lcd.clear();
  lcd.print("Locked: ShowFace");
}

void beep(int duration) {
  digitalWrite(PIN_BUZZER, HIGH);
  delay(duration);
  digitalWrite(PIN_BUZZER, LOW);
}

void successBeep() {
  beep(100);
  delay(50);
  beep(100);
}

int getFingerprintIDez() {
  uint8_t p = finger.getImage();
  if (p != FINGERPRINT_OK)  return -1;

  p = finger.image2Tz();
  if (p != FINGERPRINT_OK)  return -1;

  p = finger.fingerFastSearch();
  if (p != FINGERPRINT_OK)  return -1;
  
  return finger.fingerID;
}
