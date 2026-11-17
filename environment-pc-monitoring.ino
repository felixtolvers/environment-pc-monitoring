#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <Wire.h>

// Output pins
const uint8_t KPinI2cSda = 11;
const uint8_t KPinI2cScl = 12;
const uint8_t KPinDht = 13;

DHT dht(KPinDht, DHT11);

LiquidCrystal_I2C lcd(0x27, 16, 2);

void setup() {
    Serial.begin(115200); // Starta med baudrate 115200

    dht.begin(); // Starta dht11

    Wire.begin(KPinI2cSda, KPinI2cScl);

    lcd.init();
    lcd.backlight();

    lcd.setCursor(0, 0);
    lcd.print("Startar sensor");
    delay(2000);
    lcd.clear();
}

void loop() {
    delay(2000); // Vänta 2 sekunder mellan mätningar

    // Läser av temperatur och luftfuktighet
    float hum = dht.readHumidity();
    float temp = dht.readTemperature();

    // Kolla att avläsningen lyckades
    if(isnan(hum) || isnan(temp)) {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Kunde inte läsa värden!");
        return;
    }

    lcd.setCursor(0, 0); // Skriv ut på rad 1
    lcd.print("Temp: ");
    lcd.print(temp, 1); // 1 decimal
    lcd.print((char)223); // Symbol för grader
    lcd.print("C   "); 

    lcd.setCursor(0, 1); // Skriv ut på rad 2
    lcd.print("Fukt: ");
    lcd.print(hum, 1); 
    lcd.print("%   ");

}
