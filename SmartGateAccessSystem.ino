#include <SPI.h>
#include <MFRC522.h>
#include <ESP32Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>

// Pin definitions
#define SS_PIN 5
#define RST_PIN 15
#define SERVO_PIN 25
#define BUZZER_PIN 4
#define GREEN_LED 16
#define RED_LED 17

// Authorized RFID UID
String authorizedUID = "BE 9B 31 07";

// Password
String correctPassword = "1234";
String enteredPassword = "";

// Servo angles
#define GATE_CLOSED 105
#define GATE_OPEN 8

// RFID
MFRC522 rfid(SS_PIN, RST_PIN);

// Servo
Servo gateServo;

// LCD
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Keypad
const byte ROWS = 4, COLS = 3;
char keys[ROWS][COLS] = {
  {'1','2','3'},
  {'4','5','6'},
  {'7','8','9'},
  {'*','0','#'}
};
byte rowPins[ROWS] = {32, 33, 26, 27};
byte colPins[COLS] = {14, 13, 12};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

void grantAccess() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Access Granted!");
  digitalWrite(GREEN_LED, HIGH);
  gateServo.write(GATE_OPEN);
  delay(3000);
  gateServo.write(GATE_CLOSED);
  digitalWrite(GREEN_LED, LOW);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Scan card or");
  lcd.setCursor(0, 1);
  lcd.print("enter password");
  enteredPassword = "";
}

void denyAccess(String reason) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(reason);
  digitalWrite(RED_LED, HIGH);
  for (int i = 0; i < 2; i++) {
    tone(BUZZER_PIN, 1000, 200);
    delay(400);
  }
  digitalWrite(RED_LED, LOW);
  delay(1000);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Scan card or");
  lcd.setCursor(0, 1);
  lcd.print("enter password");
  enteredPassword = "";
}

void setup() {
  Serial.begin(115200);
  SPI.begin();
  rfid.PCD_Init();

  gateServo.attach(SERVO_PIN);
  gateServo.write(GATE_CLOSED);

  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Scan card or");
  lcd.setCursor(0, 1);
  lcd.print("enter password");
}

void loop() {
  // RFID check
  if (rfid.PICC_IsNewCardPresent() && rfid.PICC_ReadCardSerial()) {
    String uid = "";
    for (byte i = 0; i < rfid.uid.size; i++) {
      if (rfid.uid.uidByte[i] < 0x10) uid += "0";
      uid += String(rfid.uid.uidByte[i], HEX);
      if (i < rfid.uid.size - 1) uid += " ";
    }
    uid.toUpperCase();
    Serial.println("Scanned UID: " + uid);
    if (uid == authorizedUID) {
      grantAccess();
    } else {
      denyAccess("Access Denied!");
    }
    rfid.PICC_HaltA();
  }

  // Keypad check
  char key = keypad.getKey();
  if (key) {
    if (key == '#') {
      if (enteredPassword == correctPassword) {
        grantAccess();
      } else {
        denyAccess("Wrong Password!");
      }
    } else if (key == '*') {
      enteredPassword = "";
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Scan card or");
      lcd.setCursor(0, 1);
      lcd.print("enter password");
    } else {
      enteredPassword += key;
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Password:");
      lcd.setCursor(0, 1);
      for (int i = 0; i < enteredPassword.length(); i++) {
        lcd.print("*");
      }
    }
  }
}