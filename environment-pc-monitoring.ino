#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <Wire.h>
#include "esp_sleep.h"
#include <WiFi.h>
#include <WiFiUdp.h>

// Output pins
const uint8_t KPinI2cSda = 11;  // För LCD
const uint8_t KPinI2cScl = 12;  // För LCD
const uint8_t KPinDht = 13; // För temperatur och fuktighetsmätaren
const uint8_t KPinButton = 5; // För knappen 

// Wifi config
const char* ssid = "Felix";
const char* password = "Dillisar1337";
const int udpPort = 4210;

WiFiUDP udp;
char incomingPacket[255]; 
String cpuValue = "0";
String gpuValue = "0";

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

int displayPage = 0;                  // 0 = Temp/Fukt, 1 = GPU/CPU-temp
const int totalPages = 2;             // Totalt antal vyer att växla mellan
bool lastButtonState = HIGH;          // Föregående status på knappen
unsigned long lastDebounceTime = 0;   // För att filtrera bort kontaktstuds
const unsigned long debounceDelay = 50; // 50 ms debounce

void setup() {
    Serial.begin(115200); // Starta med baudrate 115200
    pinMode(PIR_WAKE_PIN, INPUT_PULLDOWN);
    pinMode(KPinButton, INPUT_PULLUP);
    currentState = STATE_INIT;

    // Anslut till Wi-Fi
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
      delay(500);
      Serial.print(".");
    }
    
    Serial.print(WiFi.localIP());

    dht.begin(); // Starta dht11

    udp.begin(udpPort); // Starta UDP-lyssnaren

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

    case STATE_ACTIVE: {
      // Håll systemet vaket så länge PIR-sensorn känner av rörelse
      if (digitalRead(PIR_WAKE_PIN) == HIGH) {
        latestActivity = millis();
      }

      bool currentButtonState = digitalRead(KPinButton);

      // Kontrollera om knappen precis trycktes ner (gick från HIGH till LOW)
      if (currentButtonState == LOW && lastButtonState == HIGH) {
        if (millis() - lastDebounceTime > debounceDelay) {
          lastDebounceTime = millis();
          latestActivity = millis(); // Håll systemet vaket när man trycker på knappen!
          
          // Byt till nästa sida (0 -> 1 -> 0...)
          displayPage = (displayPage + 1) % totalPages;
          
          lcd.clear(); // Rensa skärmen direkt vid sidbyte
          latestDhtReading = 0; // Tvinga fram omedelbar uppdatering av skärmen
        }
      }
      lastButtonState = currentButtonState;

      if (millis() - latestDhtReading >= dhtInterval) {
        latestDhtReading = millis();

        if (displayPage == 0) {
          float temp = dht.readTemperature();
          float hum = dht.readHumidity();

          if (!isnan(temp) && !isnan(hum)) {
              lcd.setCursor(0, 0); // Skriv ut på rad 1
              lcd.print("Temp: ");
              lcd.print(temp, 1);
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
        else if (displayPage == 1) {

          int packetSize = udp.parsePacket();
          if (packetSize) {
            int len = udp.read(incomingPacket, 255);
            if (len > 0) {
              incomingPacket[len] = 0;
            }

            String data = String(incomingPacket);
            int commaIndex = data.indexOf(',');

            if (commaIndex > 0) {
              // Isolera siffrorna
              cpuValue = data.substring(2, commaIndex);
              gpuValue = data.substring(commaIndex + 3);

              lcd.setCursor(0, 0);
              lcd.print("CPU-temp: ");
              lcd.print(cpuValue);
              lcd.print((char)223); // Symbol för grader
              lcd.print("C   ");

              lcd.setCursor(0, 1);
              lcd.print("GPU-temp: ");
              lcd.print(gpuValue);
              lcd.print((char)223); // Symbol för grader
              lcd.print("C   ");
            }
          } else {
            lcd.clear();
            lcd.setCursor(0, 0);
            lcd.print("Ingen data...");
          }
        }
      }

      // Gå vidare till viloläge när tiden löpt ut
      if (millis() - latestActivity > sleepTimeout) {
        currentState = STATE_PREPARE_SLEEP;
      }
      delay(20);
      break;
    }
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
