**[▶ Web-Installer öffnen](https://casanovaiptv.github.io/Multilayout-ESP-Wordclock/install/)** · [Firmware-Downloads und Releases](https://github.com/casanovaiptv/Multilayout-ESP-Wordclock/releases)

# Multilayout ESP Wordclock

**Eine Uhr, die die Zeit in Worten zeigt.** Diese Firmware steuert deine DIY-Wortuhr mit einem ESP und adressierbaren LEDs. Wähle das Layout passend zu deiner Frontplatte und stelle Farbe, Helligkeit und Anzeigemodus im Webinterface ein.

![Weboberfläche der ESP Wordclock](pics/wortuhr-webpage.png)

## In drei Schritten zur Wortuhr

1. **ESP32 anschließen.** Verbinde einen klassischen ESP32 (NodeMCU oder DevKit) per USB-Datenkabel mit dem Computer.
2. **Firmware installieren.** Öffne den [Web-Installer](https://casanovaiptv.github.io/Multilayout-ESP-Wordclock/install/) in Chrome oder Edge am Computer. Klicke auf **USB verbinden & installieren** und wähle den seriellen Port deines Boards. Sichere bei einem Update deine Einstellungen und lass **Erase device** ausgeschaltet, wenn WLAN-Daten und Einstellungen erhalten bleiben sollen.
3. **WLAN einrichten**

   - **Per WPS.** Drücke die WPS-Taste am Router und halte direkt danach den WPS-Taster an der Wortuhr etwa **3 Sekunden** gedrückt, bis die LEDs blau leuchten. Die Uhr verbindet sich automatisch mit dem Router. Wenn die Verbindung steht, leuchten die LEDs kurz grün. Beim klassischen ESP32 ist für den WPS-Taster standardmäßig **GPIO 19** eingestellt.
   - **Manuell, falls WPS nicht klappt.** Verbinde dich mit dem WLAN `Connect_to_Wordclock`. Öffne bei Bedarf [192.168.4.1](http://192.168.4.1/) und hinterlege dort die Zugangsdaten für dein Heim-WLAN.

   Anschließend erreichst du das Webinterface über die IP-Adresse der Uhr in deinem Netzwerk.

Der Web-Installer bietet die Firmware für den **klassischen ESP32** an. Für **ESP8266** und **ESP32-C3** gibt es eigene PlatformIO-Builds. Wenn dein Board beim Anschließen nicht angezeigt wird, probiere ein USB-Datenkabel, schließe andere serielle Programme und prüfe den passenden USB-Seriell-Treiber (oft CH340 oder CP210x).

## Was die Uhr kann

- **Mehrere Sprachen und Frontlayouts.** Unter anderem Deutsch mit regionalen Varianten, Schweizerdeutsch, Englisch, Französisch, Italienisch, Niederländisch, Spanisch und Türkisch. Die verfügbaren Fronten findest du unter [WordClockTypes](include/WordClockTypes).
- **Wortuhr, Digitaluhr und Effekte.** Dazu gehören Sekundenanzeige, Lauftext, Symbole, Farbwechsel und Animationen.
- **Bedienung am Handy oder Rechner.** Das Webinterface passt sich der Bildschirmgröße an. RGB- und RGBW-Streifen werden unterstützt. Mit einem LDR oder BH1750 lässt sich die Helligkeit automatisch ans Umgebungslicht anpassen.
- **Smart Home.** Über MQTT und Home Assistant Discovery steuerst du Ein/Aus, Helligkeit, Farbe und Effekte.

<p align="center">
  <img src="pics/ModeWordclock.png" alt="Wortuhr" width="220">
  <img src="pics/ModeDigitalClock.gif" alt="Digitaluhr" width="220">
  <img src="pics/SecondsInFrame.gif" alt="Sekunden im Rahmen" width="220">
</p>

## Hardware und Einstellungen

Für den Aufbau brauchst du ein passendes ESP-Board, einen adressierbaren LED-Streifen (z. B. WS2812B RGB oder SK6812 RGBW), eine Frontplatte mit passendem Buchstabenraster und eine auf den LED-Aufbau ausgelegte 5-V-Stromversorgung. Optional kannst du einen Helligkeitssensor und eine Echtzeituhr wie die DS3231 ergänzen.

- **Mechanischer Aufbau.** Frontplatte, Diffusor, Lichtgitter und LED-Träger bilden die vier Schichten. Das Lichtgitter verhindert, dass beleuchtete Buchstaben auf die Nachbarfelder überstrahlen. LED-Abstand und Verdrahtung müssen zum Raster passen.
- **LED-Anschluss.** Der Datenpin des ESP führt zum ersten `DIN` des Streifens. ESP und Streifen brauchen eine gemeinsame Masse. Bei schlangenförmiger Verdrahtung verbindet der Ausgang einer Zeile den Eingang der nächsten. Der [Schaltplan](pics/Schematic.png) zeigt den Grundaufbau.
- **Standardwerte für eigene Builds.** In [`include/Config.h`](include/Config.h) findest du das Layout, die LED- und Verdrahtungseinstellungen, den Sekundenring und das Stromlimit. Beim klassischen ESP32 ist der WPS-Taster standardmäßig auf GPIO 19 aktiviert.
- **10 × 11-Fronten mit Sekundenrahmen.** Der Sekundenring beginnt bei der **physischen LED 115**.

## Firmware selbst bauen

Installiere [PlatformIO](https://platformio.org/install) und [Node.js](https://nodejs.org/). Klone diesen Fork und wähle die Umgebung passend zu deinem Board. Das folgende Beispiel baut und flasht für einen klassischen ESP32.

```sh
git clone https://github.com/casanovaiptv/Multilayout-ESP-Wordclock.git
cd Multilayout-ESP-Wordclock
pio run -e ESP32 -t upload
```

Für die anderen Boards stehen `ESP8266` und `ESP32C3` in [`platformio.ini`](platformio.ini) zur Verfügung. Lass für einen reinen Build `-t upload` weg. Node.js und npm werden beim Build für die Weboberfläche benötigt.

## MQTT und Home Assistant

Das MQTT-Basistopic stellst du im Webinterface ein. Home Assistant kann die Uhr per MQTT Discovery als Licht-Entität hinzufügen.

| Topic | Funktion |
| --- | --- |
| `<TOPIC>/cmd` | JSON-Befehle an die Uhr senden |
| `<TOPIC>/status` | Zustand der Uhr empfangen |
| `<TOPIC>/availability` | Erreichbarkeit der Uhr abrufen |

Beispiel für einen Befehl an `<TOPIC>/cmd`:

```json
{"state":"ON","brightness":128,"color":{"h":120,"s":100},"effect":"Wordclock"}
```

`brightness` reicht von 0 bis 255. In `color` reicht `h` von 0 bis 360 und `s` von 0 bis 100. Zu den Effekten zählen `Wordclock`, `Seconds`, `Digitalclock`, `Scrollingtext`, `Rainbowcycle`, `Rainbow`, `Color` und `Symbol`. Text für `Scrollingtext` setzt du über `scrolling_text`.

## Herkunft und Lizenz

Dieser Fork basiert auf [ESPWortuhr/Multilayout-ESP-Wordclock](https://github.com/ESPWortuhr/Multilayout-ESP-Wordclock). Die Firmware steht unter der BSD-3-Clause-Lizenz. Die Mitwirkenden sind in [`package.json`](package.json) aufgeführt.
