#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <Wire.h>
#include "esp_sleep.h"
#include <WiFi.h>
#include <WiFiUdp.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

// Output pins
const uint8_t KPinI2cSda = 11;  // För LCD
const uint8_t KPinI2cScl = 12;  // För LCD
const uint8_t KPinDht = 13;     // För temperatur och fuktighetsmätaren
const uint8_t KPinButton = 5;   // För knappen 

// Wifi config
const char* ssid = "";
const char* password = "";
const int udpPort = 4210;

// Koordinater för utomhusväder (Stockholm)
const String latitude = "59.3293";
const String longitude = "18.0686";

WiFiUDP udp;
char incomingPacket[255]; 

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
WebServer server(80); // Starta webbserver på standardport 80

// Hålla koll på uppvakning/insomning
unsigned long latestActivity = 0;
const unsigned long sleepTimeout = 30 * 1000; // Somna efter 30 sekunder utan rörelse

// Hålla koll på läsningen av temp / fuktighet
unsigned long latestDhtReading = 0;
const unsigned long dhtInterval = 2000; // Läs av varannan sekund

// Hålla koll på hämtning av utomhusväder
unsigned long latestWeatherReading = 0;
const unsigned long weatherInterval = 10 * 60 * 1000; // Hämta väder var 10:e minut

float currentTemp = 0.0;
float currentHum = 0.0;

String currentCpuTemp = "0";
String currentGpuTemp = "0";

// Variabler för utomhusväder
float outdoorTemp = 0.0;
int outdoorWeatherCode = 0;

int displayPage = 0;                    // 0 = Temp/Fukt, 1 = GPU/CPU, 2 = Utomhusväder
const int totalPages = 3;               // Totalt 3 vyer
bool lastButtonState = HIGH;            // Föregående status på knappen
unsigned long lastDebounceTime = 0;     // För att filtrera bort kontaktstuds
const unsigned long debounceDelay = 50; // 50 ms debounce

// Översätt WMO väderkoder till kort text
String getWeatherDescription(int code) {
  if (code == 0) return "Klart";
  if (code >= 1 && code <= 3) return "Halvklart";
  if (code == 45 || code == 48) return "Dimma";
  if (code >= 51 && code <= 67) return "Regn";
  if (code >= 71 && code <= 77) return "Sno";
  if (code >= 80 && code <= 82) return "Regnskurar";
  if (code >= 85 && code <= 86) return "Snoskurar";
  if (code >= 95) return "Askveder";
  return "Okant";
}

// Funktion för att hämta väder från Open-Meteo
void fetchOutdoorWeather() {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    String url = "http://api.open-meteo.com/v1/forecast?latitude=" + latitude + "&longitude=" + longitude + "&current_weather=true";
    
    http.begin(url);
    int httpCode = http.GET();

    if (httpCode > 0) {
      String payload = http.getString();
      JsonDocument doc;
      DeserializationError error = deserializeJson(doc, payload);

      if (!error) {
        outdoorTemp = doc["current_weather"]["temperature"];
        outdoorWeatherCode = doc["current_weather"]["weathercode"];
        Serial.println("Utomhusvader uppdaterat!");
      } else {
        Serial.println("JSON-fel vid vaderhamtning");
      }
    } else {
      Serial.println("HTTP-fel vid vaderhamtning");
    }
    http.end();
  }
}

void handleRoot() {
  latestActivity = millis();

  String html = "<!DOCTYPE html><html lang='sv'><head>";
  html += "<meta charset='UTF-8'>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<meta http-equiv='refresh' content='5'>";
  html += "<title>ESP32-S3 Väderstation</title>";
  html += "<style>";
  html += "body { font-family: Arial, sans-serif; text-align: center; background-color: #f4f4f9; color: #333; margin-top: 30px; }";
  html += ".card { background: white; margin: 15px auto; padding: 25px; border-radius: 12px; box-shadow: 0 4px 8px rgba(0,0,0,0.1); max-width: 300px; }";
  html += "h1 { font-size: 22px; margin-bottom: 15px; }";
  html += ".value { font-size: 30px; font-weight: bold; color: #007BFF; margin: 10px 0; }";
  html += ".info { font-size: 14px; color: #666; margin-top: 20px; }";
  html += "</style></head><body>";
  
  html += "<div class='card'>";
  html += "<h1>Rumsmiljö</h1>";
  html += "<p>Temperatur</p><div class='value'>" + String(currentTemp, 1) + " &deg;C</div>";
  html += "<p>Luftfuktighet</p><div class='value'>" + String(currentHum, 1) + " %</div></div>";

  html += "<div class='card'>";
  html += "<h1>Utomhus</h1>";
  html += "<p>Temperatur</p><div class='value'>" + String(outdoorTemp, 1) + " &deg;C</div>";
  html += "<p>Väder</p><div class='value' style='font-size: 24px;'>" + getWeatherDescription(outdoorWeatherCode) + "</div></div>";
  
  html += "<div class='card'>";
  html += "<h1>Datorvärden</h1>";
  html += "<p>CPU-temperatur</p><div class='value'>" + currentCpuTemp + " &deg;C</div>";
  html += "<p>GPU-temperatur</p><div class='value'>" + currentGpuTemp + " &deg;C</div>";
  
  unsigned long timeLeft = (sleepTimeout - (millis() - latestActivity)) / 1000;
  html += "<div class='info'>Somnar om ca: " + String(timeLeft) + " sek</div>";
  html += "</div></body></html>";

  server.send(200, "text/html", html);
}

void setup() {
    Serial.begin(115200);
    pinMode(PIR_WAKE_PIN, INPUT_PULLDOWN);
    pinMode(KPinButton, INPUT_PULLUP);
    currentState = STATE_INIT;

    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
      delay(500);
      Serial.print(".");
    }
    
    Serial.println(WiFi.localIP());

    server.on("/", handleRoot);
    server.begin();
    Serial.println("Webbserver startad!");

    dht.begin();
    udp.begin(udpPort);

    // Hämta utomhusväder direkt vid start
    fetchOutdoorWeather();
    latestWeatherReading = millis();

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

void loop() {
  switch (currentState) {
    case STATE_INIT:
      latestActivity = millis();
      currentState = STATE_ACTIVE;
      break;

    case STATE_ACTIVE: {
      server.handleClient();

      if (digitalRead(PIR_WAKE_PIN) == HIGH) {
        latestActivity = millis();
      }

      bool currentButtonState = digitalRead(KPinButton);

      if (currentButtonState == LOW && lastButtonState == HIGH) {
        if (millis() - lastDebounceTime > debounceDelay) {
          lastDebounceTime = millis();
          latestActivity = millis(); 
          
          // Byt till nästa sida (0 -> 1 -> 2 -> 0...)
          displayPage = (displayPage + 1) % totalPages;
          
          lcd.clear(); 
          latestDhtReading = 0; 
        }
      }
      lastButtonState = currentButtonState;

      // Uppdatera utomhusväder om 10 minuter har gått
      if (millis() - latestWeatherReading >= weatherInterval) {
        latestWeatherReading = millis();
        fetchOutdoorWeather();
      }

      if (millis() - latestDhtReading >= dhtInterval) {
        latestDhtReading = millis();

        float temp = dht.readTemperature();
        float hum = dht.readHumidity();

        if (!isnan(temp) && !isnan(hum)) {
          currentTemp = temp;
          currentHum = hum;
        } else {
          Serial.println("Could not read values");
        }

        int packetSize = udp.parsePacket();
        if (packetSize) {
          int len = udp.read(incomingPacket, 255);
          if (len > 0) {
            incomingPacket[len] = 0;
          }

          String data = String(incomingPacket);
          int commaIndex = data.indexOf(',');

          if (commaIndex > 0) {
            currentCpuTemp = data.substring(2, commaIndex);
            currentGpuTemp = data.substring(commaIndex + 3);
          } else {
            lcd.clear();
            lcd.setCursor(0, 0);
            lcd.print("Ingen data...");
          }
        }

        if (displayPage == 0) {
          lcd.setCursor(0, 0);
          lcd.print("Temp: ");
          lcd.print(currentTemp, 1);
          lcd.print((char)223);
          lcd.print("C   "); 

          lcd.setCursor(0, 1);
          lcd.print("Fukt: ");
          lcd.print(currentHum, 1); 
          lcd.print("%   ");
        }
        else if (displayPage == 1) {
          lcd.setCursor(0, 0);
          lcd.print("CPU-temp: ");
          lcd.print(currentCpuTemp);
          lcd.print((char)223);
          lcd.print("C   ");

          lcd.setCursor(0, 1);
          lcd.print("GPU-temp: ");
          lcd.print(currentGpuTemp);
          lcd.print((char)223);
          lcd.print("C   ");
        }
        // Sida 3 för utomhusväder
        else if (displayPage == 2) {
          lcd.setCursor(0, 0);
          lcd.print("Ute: ");
          lcd.print(outdoorTemp, 1);
          lcd.print((char)223);
          lcd.print("C     ");

          lcd.setCursor(0, 1);
          lcd.print(getWeatherDescription(outdoorWeatherCode));
          lcd.print("        "); // Rensa eventuella gamla tecken
        }
      }

      if (millis() - latestActivity > sleepTimeout) {
        currentState = STATE_PREPARE_SLEEP;
      }
      delay(20);
      break;
    }

    case STATE_PREPARE_SLEEP:
      server.stop();
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Going to sleep");
      delay(2000);
      lcd.clear();
      lcd.noBacklight();
      delay(100);
      Serial.flush();

      esp_sleep_enable_ext0_wakeup(PIR_WAKE_PIN, 1);
      esp_deep_sleep_start();
      break;
  }
}