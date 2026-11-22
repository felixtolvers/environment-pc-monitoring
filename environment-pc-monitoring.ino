#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <Wire.h>
#include "esp_sleep.h"

// Output pins
const uint8_t KPinI2cSda = 11;  // För LCD
const uint8_t KPinI2cScl = 12;  // För LCD
const uint8_t KPinDht = 13; // För temperatur och fuktighetsmätaren

#define PIR_WAKE_PIN GPIO_NUM_4 // För PIR

// States för att enklare hålla kolla på de olika statusarna
enum SystemState {
  STATE_INIT,
  STATE_ACTIVE,
  STATE_PREPARE_SLEEP
};

SystemState currentState = STATE_INIT;

DHT dht(KPinDht, DHT11);
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Hålla koll på uppvakning/insomning
unsigned long latestActivity = 0;
const unsigned long sleepTimeout = 30 * 1000; // Somna efter 30 sekunder utan rörelse

// Hålla koll på läsningen av temp / fuktighet
unsigned long latestDhtReading = 0;
const unsigned long dhtInterval = 2000; // Läs av varannan sekund, inte för ofta

void setup() {
    Serial.begin(115200); // Starta med baudrate 115200
    pinMode(PIR_WAKE_PIN, INPUT_PULLDOWN);
    currentState = STATE_INIT;

    dht.begin(); // Starta dht11

    Wire.begin(KPinI2cSda, KPinI2cScl);

    lcd.init();
    lcd.backlight();

    lcd.setCursor(0, 0);
    lcd.print("Motion detected");
    lcd.setCursor(0, 1);
    lcd.print("starting...");
    delay(2000);
    lcd.clear();
}

void loop() {switch (currentState) {
    case STATE_INIT:
      // Sätt senaste rörelse till nu och gå vidare till active
      latestActivity = millis();
      currentState = STATE_ACTIVE;
      break;

    case STATE_ACTIVE:
      // Håll systemet vaket så länge PIR-sensorn känner av rörelse
      if (digitalRead(PIR_WAKE_PIN) == HIGH) {
        latestActivity = millis();
      }

      if (millis() - latestDhtReading >= dhtInterval) {
        latestDhtReading = millis();
        float temp = dht.readTemperature();
        float hum = dht.readHumidity();

        if (!isnan(temp) && !isnan(hum)) {
            lcd.setCursor(0, 0); // Skriv ut på rad 1
            lcd.print("Temp: ");
            lcd.print(temp, 1); // 1 decimal
            lcd.print((char)223); // Symbol för grader
            lcd.print("C   "); 

            lcd.setCursor(0, 1); // Skriv ut på rad 2
            lcd.print("Fukt: ");
            lcd.print(hum, 1); 
            lcd.print("%   ");
        } else {
          Serial.println("Could not read values");
        }
      }

      // Gå vidare till viloläge när tiden löpt ut
      if (millis() - latestActivity > sleepTimeout) {
        currentState = STATE_PREPARE_SLEEP;
      }
      delay(100);
      break;

    case STATE_PREPARE_SLEEP:
      lcd.clear();
      lcd.setCursor(0, 0); // Skriv ut på rad 1
      lcd.print("Going to sleep");
      delay(2000);
      lcd.clear();
      lcd.noBacklight();
      delay(100);
      Serial.flush();

      // Väck ESP32-S3 när PIR-pinnen blir HÖG (1)
      esp_sleep_enable_ext0_wakeup(PIR_WAKE_PIN, 1);
      esp_deep_sleep_start();
      break;
  }

}
