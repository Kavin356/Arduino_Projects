#include <EEPROM.h>
#include <LiquidCrystal.h>
#include <Keypad.h>

#include <SoftwareSerial.h>

#define EEPROM_ADDR 0 // EEPROM Address to Store Password

// LCD Connections (Non-I2C)
LiquidCrystal lcd(13,12,5,4,3,2);

// Bluetooth Module
SoftwareSerial bluetooth(6,9); // RX, TX


// Buzzer & LEDs
const int buzzer = 7;
const int greenLED = 0;
const int redLED = 8;

// Keypad Setup
const byte ROWS = 4;
const byte COLS = 4;
char keys[ROWS][COLS] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};
byte rowPins[ROWS] = {A0,A1,A2,A3};
byte colPins[COLS] = {A4,A5,11,10};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// System Variables
String password = "1234"; // Default Password
String inputPassword = "";
int failedAttempts = 0;
bool lockout = false;
bool keypadLocked = false;
String otp = "";

void setup() {
    lcd.begin(16, 2);
    bluetooth.begin(9600);
    
    pinMode(buzzer, OUTPUT);
    pinMode(greenLED, OUTPUT);
    pinMode(redLED, OUTPUT);
    
    lcd.print("Smart Lock Ready");
    delay(2000);
    lcd.clear();
    loadPassword();
}

void loop() {
    if (lockout) {
        lcd.setCursor(0, 0);
        lcd.print("LOCKED! Wait 30s");
        delay(30000); // 30-second lockout
        failedAttempts = 0;
        lockout = false;
        lcd.clear();
    }

    lcd.setCursor(0, 0);
    lcd.print("Enter Password:");

    char key = keypad.getKey();
    if (key) {
        if (key == 'A') { 
            keypadLocked = !keypadLocked; // Toggle Lock/Unlock
            lcd.clear();
            lcd.print(keypadLocked ? "Keypad Locked" : "Keypad Unlocked");
            delay(1000);
            lcd.clear();
            lcd.print("Enter Password:");
        }
        
        if (keypadLocked) return; // If locked, ignore input
        
        if (key == '#') {
            checkPassword();
        } else if (key == '*') {
            inputPassword = "";
            lcd.setCursor(0, 1);
            lcd.print("Cleared!      ");
            delay(2000);
            lcd.clear();
            
        } else {
            inputPassword += key;
            lcd.setCursor(0, 1);
            lcd.print(inputPassword);
        }
    }

    if (bluetooth.available()) {
        String command = bluetooth.readString();
        command.trim();
        if (command.startsWith("SET:")) {
            password = command.substring(4);
            savePassword();
            bluetooth.println("Password Updated!");
        } else if (command.startsWith("OTP")) {
            generateOTP();
            bluetooth.println("OTP: " + otp);
        }
    }
}

// Check Password
void checkPassword() {
    if (inputPassword == password || inputPassword == otp) {
        lcd.clear();
        lcd.print("Access Granted!");
	      digitalWrite(redLED, LOW);
        digitalWrite(buzzer, LOW);
        digitalWrite(greenLED, HIGH);
        
        delay(3000);
        
        digitalWrite(greenLED, LOW);
        logAccess(1); // Log Success
    } else {
        lcd.clear();
        lcd.print("Access Denied!");
	      digitalWrite(greenLED, LOW);
        digitalWrite(redLED, HIGH);
        digitalWrite(buzzer, HIGH);
        delay(3000);
        digitalWrite(buzzer, LOW);
        digitalWrite(redLED, LOW);
        failedAttempts++;
        logAccess(0); // Log Failure

        if (failedAttempts >= 3) {
            lockout = true;
            lcd.clear();
            lcd.print("System Locked!");
            bluetooth.print("Someone is trying to unlock your door!");
             
        }
    }
    inputPassword = "";
    delay(1000);
    lcd.clear();
}

// Save Password to EEPROM
void savePassword() {
    for (int i = 0; i < password.length(); i++) {
        EEPROM.write(EEPROM_ADDR + i, password[i]);
    }
    EEPROM.write(EEPROM_ADDR + password.length(), '\0');
}

// Load Password from EEPROM
void loadPassword() {
    char storedPassword[10];
    for (int i = 0; i < 10; i++) {
        storedPassword[i] = EEPROM.read(EEPROM_ADDR + i);
    }

    if (storedPassword[0] == '\0' || storedPassword[0] == 255) { 
        // EEPROM is empty or corrupted, reset password
        password = "1234";
        savePassword(); // Save default password
    } else {
        password = String(storedPassword);
    }
}


// Generate OTP
void generateOTP() {
    otp = "";
    for (int i = 0; i < 4; i++) {
        otp += String(random(0, 9));
    }
}

// Log Access in EEPROM
void logAccess(int status) {
    int addr = 20; // Start Address for Log
    for (int i = 0; i < 10; i++) {
        if (EEPROM.read(addr + i) == 255) { // Find Empty Slot
            EEPROM.write(addr + i, status);
            break;
        }
    }
}
