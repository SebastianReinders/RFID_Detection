

/*
Code by Sebastian Reinders

This code is used to open a door with a servo motor which activates when the RDIF scanner detects a card
which has been authorized. When an authorized card is presented, a green LED lights up, and a short 3 burst beep
is made by the active buzzer. When a non-authorized card is presented, a red LED lights up, and a long beep is made by the active buzzer.

Components in this project include: Arduino Uno R4, Active Buzzer, Green and Red LED, I2C LCD Screen, Servo Motor, RFID-RC522.

*/

#include <SPI.h>
#include <MFRC522.h>
#include <Stepper.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>


/* -------------------- Pin Configuration -------------------- */
// RFID (SPI)
#define SS_PIN   4   // SDA / SS
#define RST_PIN  5   // Reset


// Buzzer
#define BUZ_PIN 10

/* -------------------- Constants -------------------- */
#define STEPS_PER_REV 2048
#define MOTOR_SPEED_RPM 16
#define ID_LEN 4

// Authorized card UID (replace with your own card’s UID)
byte authorizedID[ID_LEN] = { 0x49, 0x54, 0x97, 0x04 };

/* -------------------- Objects -------------------- */
MFRC522 rfid(SS_PIN, RST_PIN);
Stepper stepper(STEPS_PER_REV, IN1, IN3, IN2, IN4);
LiquidCrystal_I2C lcd(0x27, 16, 2);

const int servoPin = 9;  // Define the servo pin
int angle = 0;           // Initialize the angle variable to 0 degrees
Servo servo; 

const int GledPin = 8;
const int RledPin = 7;

/* -------------------- Setup -------------------- */
void setup() {
  Serial.begin(9600);
  SPI.begin();
  rfid.PCD_Init();
  stepper.setSpeed(MOTOR_SPEED_RPM);
  pinMode(BUZ_PIN, OUTPUT);
  servo.attach(servoPin);

  servo.write(0);

  pinMode(GledPin, OUTPUT);
  pinMode(RledPin, OUTPUT);

  Serial.println("RFID Door Lock System Initialized");
  Serial.println("Scan your card...");

  lcd.init();      // Initialize LCD
  lcd.backlight(); // Turn on backlight

  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("RFID Door Lock");
  lcd.setCursor(0, 1); lcd.print("Initializing...");
  delay(800);

  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Ready");
  lcd.setCursor(0, 1); lcd.print("Scan your card...");
  Serial.println("RFID Door Lock System Initialized");
  Serial.println("Scan your card...");

}

/* -------------------- Main Loop -------------------- */
void loop() {
  // Wait for a new card
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) return;

  Serial.print("Card UID: ");
  for (byte i = 0; i < rfid.uid.size; i++) {
    Serial.print(rfid.uid.uidByte[i] < 0x10 ? " 0" : " ");
    Serial.print(rfid.uid.uidByte[i], HEX);
  }
  Serial.println();

  lcd.clear();
  lcd.setCursor(0,0);
  

  // Check authorization
  if (checkID(rfid.uid.uidByte)) {
    Serial.println("Access Granted");
    lcd.print("Access Granted");
    lcd.setCursor(0,1); lcd.print("Opening Door...");
    digitalWrite(GledPin, HIGH);
    successBeep();
    openDoor();
    delay(1000);
    lcd.clear();
    lcd.setCursor(0,0); lcd.print("Access Granted");
    lcd.setCursor(0,1); lcd.print("Closing Door...");
    closeDoor();
    digitalWrite(GledPin, LOW);
  } else {
    Serial.println("Access Denied");
    lcd.print("Accress Denied");
    digitalWrite(RledPin, HIGH);
    failBeep();
    digitalWrite(RledPin, LOW);
  }

  rfid.PICC_HaltA();        // Halt the current card
  rfid.PCD_StopCrypto1();   // Stop encryption on PCD
  delay(500);

  lcd.clear();
  lcd.setCursor(0,0); lcd.print("Ready");
  lcd.setCursor(0,1); lcd.print("Scan your card...");
}

/* -------------------- Helper Functions -------------------- */
bool checkID(byte *readID) {
  for (byte i = 0; i < ID_LEN; i++) {
    if (readID[i] != authorizedID[i]) return false;
  }
  return true;
}

void successBeep() {
  for (int i = 0; i < 3; i++) {
    digitalWrite(BUZ_PIN, HIGH);
    delay(100);
    digitalWrite(BUZ_PIN, LOW);
    delay(100);
  }
}

void failBeep() {
  digitalWrite(BUZ_PIN, HIGH);
  delay(500);
  digitalWrite(BUZ_PIN, LOW);
}

void openDoor() {
  for (angle = 0; angle < 180; angle++) {
    servo.write(angle);
    delay(15);
}
}

void closeDoor(){
  for (angle = 180; angle > 0; angle--) {
    servo.write(angle);
    delay(15);
}

}
