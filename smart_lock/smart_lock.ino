
#include <Wire.h>
#include <Key.h>
#include <Keypad.h>
#include <LiquidCrystal_I2C.h>
#include <SPI.h>
#include <MFRC522.h>
#include <Servo.h>


#define SS_PIN 10
#define RST_PIN 9

MFRC522 rfid(SS_PIN, RST_PIN);


LiquidCrystal_I2C lcd(0x27, 16, 2);


#define SERVO_PIN A3

#define LOCK_POSITION 0
#define UNLOCK_POSITION 90

Servo lockServo;


const byte row = 4;
const byte col = 4;

byte row_pins[row] = {4, 5, 6, 7};
byte col_pins[col] = {8, A0, A1, A2};

char arr[row][col] = {
  {'D', 'C', 'B', 'A'},
  {'#', '9', '6', '3'},
  {'0', '8', '5', '2'},
  {'*', '7', '4', '1'}
};

Keypad keypad = Keypad(
  makeKeymap(arr),
  row_pins,
  col_pins,
  row,
  col
);


String password = "1337#";
String entered = "";

byte authorizedUID[] = {
  0x25, 0xA1, 0x17, 0xD3
};

const byte authorizedUIDSize = sizeof(authorizedUID);
bool started = false;
int attempts = 0;


void setupServo() {

  lockServo.attach(SERVO_PIN);

  lockServo.write(LOCK_POSITION);

  delay(300);

  Serial.println("Servo Initialized");
  Serial.println("Door Locked");
}


void showBanner() {
  lcd.clear();

  lcd.setCursor(3, 0);
  lcd.print("SMART LOCK");

  lcd.setCursor(0, 1);
  lcd.print("*:Enter B:Info");
}

void showPassword() {

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("Password:");
}


void what_inside() {

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("Wrong Attempts:");

  lcd.setCursor(0, 1);
  lcd.print(attempts);

  delay(2500);

  showBanner();
}

void unlockDoor() {

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("DOOR UNLOCKED");

  lcd.setCursor(0, 1);
  lcd.print("Welcome!");

  Serial.println("DOOR UNLOCKED");

  lockServo.write(UNLOCK_POSITION);

  delay(5000);
  lockServo.write(LOCK_POSITION);

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("DOOR LOCKED");

  Serial.println("DOOR LOCKED");

  delay(1500);

  entered = "";
  started = false;

  showBanner();
}

void checkRFID() {

  if (!rfid.PICC_IsNewCardPresent()) {
    return;
  }

  if (!rfid.PICC_ReadCardSerial()) {
    return;
  }

  Serial.print("Card UID: ");

  for (byte i = 0; i < rfid.uid.size; i++) {

    if (rfid.uid.uidByte[i] < 0x10) {
      Serial.print("0");
    }

    Serial.print(rfid.uid.uidByte[i], HEX);
    Serial.print(" ");
  }

  Serial.println();

  bool authorized = true;

  if (rfid.uid.size != authorizedUIDSize) {

    authorized = false;

  }

  else {

    for (byte i = 0; i < authorizedUIDSize; i++) {

      if (rfid.uid.uidByte[i] != authorizedUID[i]) {

        authorized = false;
        break;
      }
    }
  }

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();

  if (authorized) {

    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("SUCCESS");

    lcd.setCursor(0, 1);
    lcd.print("RFID Accepted");

    Serial.println("RFID SUCCESS");

    delay(1000);

    entered = "";
    started = false;

    unlockDoor();
  }

  else {

    attempts++;

    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("FALSE");

    lcd.setCursor(0, 1);
    lcd.print("Unknown Card");

    Serial.println("RFID DENIED");

    delay(2000);

    showBanner();
  }
}


void setup() {

  Serial.begin(9600);

  lcd.init();
  lcd.backlight();

  setupServo();

  pinMode(SS_PIN, OUTPUT);

  SPI.begin();

  rfid.PCD_Init();

  Serial.println("Smart Lock Ready");
  Serial.println("Scan your RFID card");

  showBanner();
}


void loop() {

  checkRFID();

  char key = keypad.getKey();

  if (key != NO_KEY) {

    if (!started) {

      if (key == '*') {

        started = true;
        entered = "";

        showPassword();
      }

      else if (key == 'B') {

        what_inside();
      }

      return;
    }

    if (key == '*') {

      entered = "";

      showPassword();
    }

    else {
      if (entered.length() < password.length()) {

        entered += key;

        lcd.setCursor(0, 1);
        lcd.print("                ");

        lcd.setCursor(0, 1);

        for (int i = 0; i < entered.length(); i++) {
          lcd.print("*");
        }

        Serial.println(key);
      }
      if (entered.length() == password.length()) {

        lcd.clear();

        if (entered == password) {

          lcd.setCursor(0, 0);
          lcd.print("SUCCESS");

          Serial.println("PASSWORD SUCCESS");

          delay(1000);

          unlockDoor();
        }

        else {

          attempts++;

          lcd.setCursor(0, 0);
          lcd.print("FALSE");

          Serial.println("PASSWORD FALSE");

          Serial.print("Wrong attempts: ");
          Serial.println(attempts);

          delay(2000);

          entered = "";
          started = false;

          showBanner();
        }
      }
    }
  }
}
