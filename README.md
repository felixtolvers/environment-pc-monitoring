# Skrivbordsassistent & Miljömonitor (ESP32-S3)

En smart, energisnål skrivbordsenhet baserad på **ESP32-S3** som övervakar inomhusklimat, datorns hårdvarutemperaturer (CPU/GPU) och lokalt väder – med automatisk närvarodetektering och webbgränssnitt.

---

### Idé och koncept
Projektet går ut på att bygga en kompakt skrivbordsassistent som läser av temperatur och luftfuktighet i rummet och presenterar detta på en LCD-skärm. För att spara ström och undvika störande ljus ligger enheten i viloläge tills en infraröd rörelsesensor (PIR) känner av att någon närmar sig skrivbordet. I takt med att projektet byggs ut hämtas även lokalt väder samt temperaturdata från datorns CPU och GPU via Wi-Fi, kompletterat med status-LED:er och ett webbgränssnitt.

### Problem att lösa & möjlighet att förverkliga
* **Konkret problem/möjlighet:** Vid gaming eller intensivt datorarbete är det lätt att missa att rummet blir kvavt eller att datorns komponenter går varma, samtidigt som man ofta vill ha snabb koll på utomhusvädret utan att behöva växla fönster på datorn.
* **Lösning:** Konceptet skapar en dedikerad, energieffektiv informationshubb på skrivbordet som väcks automatiskt vid närvaro och ger omedelbar visuell återkoppling via skärm, LED-indikatorer och mobil/webbläsare.

### Målgrupp
* Datoranvändare, gamers och hemarbetare som vill ha snabb överblick över både arbetsmiljö (rumsklimat), datorns prestanda/kylbehov och lokalt väder.

### Systemkontext och blockschema
Systemet består av en lokal mikrokontroller (ESP32-S3) som kommunicerar med lokala sensorer/aktuatorer via GPIO/I2C samt med omvärlden (PC-klient, väder-API och webbklient) via Wi-Fi.

```text
+-----------------------------------------------------------------------+
|                         OMVÄRLD & NÄTVERK (Wi-Fi)                     |
|                                                                       |
|  [ Dator (CPU/GPU-temp) ]   [ Väder-API ]   [ Webbläsare (PC/Mobil) ] |
+-------------+---------------------+---------------------+-------------+
              | (HTTP/MQTT)         | (REST API)          | (Web Server)
              v                     v                     v
+-----------------------------------------------------------------------+
|                       ESP32-S3 (Huvudenhet)                           |
|                                                                       |
|  [ In-data ]                                   [ Ut-data / UI ]       |
|  * IR-rörelsesensor (Väckning)                 * LCD-modul (Info)     |
|  * DHT11 (Rumstemp & luftfuktighet)            * LED (Grön/Gul/Röd)   |
|  * Tryckknapp (Växla vy)                                              |
+-----------------------------------------------------------------------+
```

---

### 1. Huvudfunktioner
* **Systemets grundvärde:** Enkel, strömsnål och överblick över fysisk arbetsmiljö, datorhälsa och väder på en och samma plats.

#### Funktionella krav / mål
1. **Energibesparande viloläge:** Systemet ska befinna sig i viloläge (skärm avstängd/nedtonad) när ingen är i närheten och vakna automatiskt vid utslag från IR-sensorn.
2. **Klimatövervakning:** Systemet ska mäta rummets temperatur och luftfuktighet med DHT11 och presentera värdena tydligt på LCD-skärmen.
3. **Hårdvaruövervakning (Utökning):** Systemet ska kunna ta emot CPU- och GPU-temperaturer från en ansluten dator över Wi-Fi.
4. **Visuell temperaturvarning:** Status-LED:er ska indikera temperaturnivåer enligt tröskelvärden: **Grönt** (normalt), **Gult** (förhöjt) och **Rött** (kritiskt varmt – indikerar behov av bättre kylning eller vädring).
5. **Väderdata & Vynavigering:** Systemet ska hämta lokalt väder via Wi-Fi och låta användaren växla mellan vyer (Rumsklimat, PC-temperaturer, Väder) med hjälp av en fysisk tryckknapp.
6. **Webbgränssnitt:** Enheten ska hosta eller skicka data till ett webbgränssnitt åtkomligt via mobil och dator.

#### Icke-funktionella krav / mål
* **Responsivitet:** Enheten ska vakna från viloläge vid rörelse.
* **Tillförlitlighet:** Sensordata och Wi-Fi-anslutning ska återansluta automatiskt vid eventuella avbrott utan att systemet hänger sig.
* **Låg energiförbrukning:** Minimera strömförbrukning när skrivbordet är obemannat.

### 2. Användarupplevelse (UX)
* **Känsla:** Diskret, modern och responsiv – en "tyst" assistent som inte lyser upp rummet i onödan men alltid är redo när man sätter sig vid skrivbordet.
* **Användbarhet:** Intuitiv avläsning med tydlig färgkodning (LED) och enkel växling mellan vyer med ett knapptryck, samt mer detaljerad historik/översikt i mobilen eller datorns webbläsare.
* **Var:** Lokalt på skrivbordet (fysisk enhet) samt trådlöst via lokalt nätverk (webbgränssnitt i mobil/dator).

### 3. Plattform
* **Användargränssnitt:** LCD-display (text/siffror), 3x LED (Grön, Gul, Röd), fysisk tryckknapp, webbgränssnitt (HTML/CSS/JS via webbläsare på dator/mobil).
* **Operativsystem / Firmware:** FreeRTOS (inbyggt i ESP32-core) / Bare-metal loop via Arduino-ramverket.
* **Kommunikation:** Wi-Fi (802.11 b/g/n) för HTTP/REST och lokal webbserver, I2C (för LCD), Digital GPIO (för DHT11, IR-sensor, LED och knapp).
* **Processor / Chipset:** Espressif ESP32-S3 (Dual-core Xtensa LX7, inbyggt Wi-Fi & Bluetooth).
* **Verktygskedja (Toolchain):** VS CODE (Arduino Maker Workshop), C/C++, Python (för eventuellt PC-skript som skickar CPU/GPU-temp).

### 4. Utvecklings-, verifierings- och kvalitetssäkringsverktyg
* **Verifiering & Test:** Seriell monitor (UART) för felsökning av sensorvärden samt enhetstester av Wi-Fi- och API-anrop.
* **CAD-verktyg:** KiCad (för kopplingsscheman) samt Fusion 360 / Tinkercad (för framtida 3D-printat chassi).
* **AI-verktyg:** LLM-assistent Gemini för kodstrukturering, felsökning, dokumentation och optimering av webbgränssnitt.

---

Prototypen byggs på kopplingsdäck (breadboard) med komponenter från *Freenove Ultimate Starter Kit for ESP32-S3*.

### Hårdvarukomponenter
* **Mikrokontroller:** ESP32-S3 monterad på breadboard.
* **Sensorer:**
  * *DHT11:* Digital temperatur- och luftfuktighetssensor (läser av rummet).
  * *Infrared Motion Sensor (PIR):* Rörelsedetektor som genererar en digital signal (HIGH) när rörelse upptäcks för att väcka enheten.
* **Aktörer (Ljus):**
  * *LED-lampor (Grön, Gul, Röd):* Kopplade via strömbegränsande motstånd ($220\ \Omega$) till varsin GPIO-pin för att indikera temperaturnivåer.
* **Användargränssnitt:**
  * *LCD-modul (I2C LCD1602):* Visar aktuell data (temperatur, fuktighet, PC-temp, väder).
  * *Push button (Tryckknapp):* Kopplad med pull-up/pull-down för att bläddra mellan olika informationsvyer på skärmen.
  * *Webbgränssnitt:* Webbsida som serveras av ESP32-S3 för fjärravläsning via mobil/dator.

### Kopplingsöversikt (Preliminär pinout)
| Komponent | Anslutning / Gränssnitt | Funktion |
| :--- | :--- | :--- |
| **LCD-modul** | I2C (SDA / SCL) | Visar text och mätvärden |
| **DHT11** | Digital GPIO | Läser av rumstemp & luftfuktighet |
| **IR-sensor (PIR)** | Digital GPIO | Väcker systemet vid närvaro |
| **Tryckknapp** | Digital GPIO | Växlar visningsläge på LCD |
| **Grön / Gul / Röd LED** | Digital GPIO | Visuell temperaturindikator |

---

### Demo & Kodstruktur
Systemet utvecklas stegvis i C/C++:
1. **Fas 1 (Lokal bas):** Läsa av DHT11, skriva ut på LCD och styra bakgrundsbelysning/viloläge med IR-sensorn.
2. **Fas 2 (Indikatorer & Meny):** Lägga till tryckknapp för menyväxling samt grön/gul/röd LED-logik.
3. **Fas 3 (Nätverk & PC-data):** Koppla upp mot Wi-Fi, hämta väderdata och ta emot CPU/GPU-temperaturer från datorn samt aktivera webbgränssnittet.

### Loggbok: Problem och lösningar
* *Problem 1 (Exempel - Kontaktstuds i knapp):* Systemet var vaket för länge
  * *Lösning:* Reglerade det fysiska reläet på PIR-sensorn

### Dokumentation av rigg
* Video på demo finns i repot / i Zip-filen

---

När breadboard-riggen är verifierad är nästa steg att ta fram en permanent och estetiskt tilltalande produkt för skrivbordet.

### Skiss & Designval för framtida prototyp
* **Materialval & Miljörelation:** Ett kompakt, vinklat chassi utskrivet i återvinningsbar PLA-plast eller träfiber-PLA för att smälta in på ett modernt skrivbord. Ventilationsgaller placeras strategiskt runt DHT11-sensorn så att värme från ESP32-chippet inte påverkar mätningarna av rumstemperaturen.
* **Vad som bör ingå (Framtida funktioner):**
  * Eget kretskort (PCB) istället för breadboard och lösa kablar.
  * Utökade skrivbordsassistent-funktioner: Pomodoro-timer för fokuspass, notiser från datorn, samt möjlighet att styra en smart fläkt (via relä eller Wi-Fi-plugg) automatiskt om rumstemperaturen blir för hög.
  * Uppgradering till en OLED- eller TFT-färgskärm för rikare grafik.
* **Preliminär BoM-skiss (Bill of Materials):**
  * ESP32-S3 utvecklingskort (eller ren modul på eget PCB)
  * Temperatur-/fuktighetssensor (uppgradering till DHT22 eller BME280 för högre precision)
  * PIR- eller mmWave-närvarosensor (mmWave känner även av om man sitter helt stilla vid datorn)
  * I2C LCD / OLED-display, 3x LED, taktila tryckknappar, USB-C strömförsörjning, 3D-printat hölje.
* **Lärdomar från riggen:** Placeringen av temperatursensorn är kritisk (måste isoleras från ESP32:ans egen värmeutveckling). Dessutom märks att en vanlig IR-sensor kräver rörelse, vilket gör att skärmen kan slockna om man sitter helt stilla och läser.
* **Kostnads- och säkerhetsaspekter:**
  * *Kostnad:* Låg komponentkostnad (ca 150–300 kr i inköp), vilket gör enheten mycket prisvärd jämfört med kommersiella skrivbordsdisplayer.
  * *Säkerhet:* Eftersom enheten kommunicerar över lokalt Wi-Fi bör webbgränssnittet och endpointen för PC-data skyddas med enkel autentisering/API-nyckel så att obehöriga på nätverket inte kan skicka falsk data.

### Värden & Vidareutveckling
* **Värden:** Ökad medvetenhet om inomhusklimat och hårdvaruslitage, minskad strömförbrukning genom smart närvarostyrning och hög anpassningsbarhet som skrivbordsassistent.
* **Områden för vidare utforskning:** Testa mmWave-radar istället för IR för exakt närvarodetektering, utveckla en smidig bakgrundstjänst (daemon) för Windows/Linux som automatiskt strömmar hårdvarudata, samt genomföra användartester för att se vilka skrivbordsfunktioner (t.ex. notiser, kalender, timer) som ger mest nytta i vardagen.

---