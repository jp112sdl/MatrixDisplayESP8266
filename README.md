# MatrixDisplayESP8266

![Sample1](/images/Sample1.png)


## benötigte Hardware
* 1x Wemos D1 mini (z.B.: http://www.ebay.de/itm/172357074201)
* 2x Dot Matrix Modul 4 8x8 1088AS Matrix mit MAX7219-Treiber (z.B.: http://www.ebay.de/itm/232176384928)
* 2x Taster (beliebig... irgendwas, das beim Draufdrücken schließt :smiley:)
* optional: 1x LDR (Fotowiderstand, z.B. GL5528) + 1x Widerstand 10 kΩ für die automatische Helligkeitsregelung

## Verdrahtung
DotMatrix | Wemos D1
------------ | -------------
VCC       | +5V
GND       | GND
DIN       | D7
CLK       | D5
CS        | D8
Taste1 | D1
Taste2 | D2
LDR | A0

Die Taster an D1 und D2 sind gegen GND zu schalten. *(Pullup-Widerstand wird nicht benötigt)*

### Lichtsensor (LDR) an A0
```
3V3 ---[ LDR ]---+--- A0
                 |
               [10k]
                 |
GND -------------+
```
Je heller die Umgebung, desto größer der Messwert (0..1023). Der Sensor ist nur nötig, wenn die Helligkeit im Modus *Auto* geregelt werden soll.

![Konfiguration1](/images/Back1.jpg)

## Programmierung 

Wie der Wemos D1 (Mini) angeschlossen und in die Arduino IDE integriert wird, ist hier gut beschrieben:

http://www.instructables.com/id/Programming-the-WeMos-Using-Arduino-SoftwareIDE/

Dort wird zwar das große Board gezeigt, aber die Integration in Arduino ist identisch mit dem Mini.

Benötigt werden:
* ESP8266 Arduino Core **3.x** (getestet mit 3.1.2), Board: *LOLIN(WEMOS) D1 R2 & mini*
* Bibliotheken (über den Bibliotheksverwalter): **MD_Parola**, **MD_MAX72XX**, **ArduinoJson** (Version 6 oder 7)

Die Bibliothek *Time* wird nicht mehr benötigt (Uhrzeit kommt jetzt über die SNTP-Funktion des ESP8266-Cores).

Kompilieren per Kommandozeile:
```
arduino-cli compile -b esp8266:esp8266:d1_mini .
```

**Hinweis zum Update von älteren Versionen:** Die Konfiguration liegt jetzt im Dateisystem LittleFS statt SPIFFS.
Beim ersten Start nach dem Update wird die alte Konfiguration automatisch übernommen. Die WLAN-Zugangsdaten bleiben erhalten.

## Taster - Funktion
* Drücken der Taste 1 ändert die Helligkeit der DotMatrix-Anzeige (nur im Helligkeitsmodus *Manuell*; im Modus *Auto* ist die Taste ohne Funktion)
* Drücken der Taste 2 wechselt zwischen dem Automatik-Modus (nacheinander Einblenden der Werte) und der Auswahl einer fixen Anzeige eines bestimmten Wertes.
* ein Gedrückthalten der Taste 1 oder der Taste 2 bei Einschalten/Stromzufuhr startet das Modul in den Konfigurationsmodus

## Konfiguration
Wird einer der beiden Taster bei Einschalten/Stromzufuhr gedrückt gehalten, startet das Modul im AP-Modus.
Es erscheint bei der WLAN-Suche vom Notebook/Handy ein neues WLAN namens DotMatrix-xx:xx:xx:xx:xx:xx.
Nach dem Verbinden mit diesem WLAN wird automatisch ein Popup des Konfigurationsportals geöffnet.

**WLAN konfigurieren** anklicken

![Konfiguration1](/images/Konfiguration1.png)


![Konfiguration2](/images/Konfiguration2.png)

**Beispiel**

![Konfiguration3](/images/Konfiguration3.png)



## Webinterface
Im laufenden Betrieb ist das Display per Browser erreichbar:
* `http://<IP-Adresse>/` (die IP wird beim Start kurz auf dem Display angezeigt)
* oder `http://DotMatrix-XXXXXX.local/` (mDNS, XXXXXX = Chip-ID)

Dort lassen sich ohne AP-Modus einstellen:
* Daten-URL, Abrufintervall, Anzeigedauer, Animationsgeschwindigkeit
* **Helligkeit: Auto / Manuell**
  * *Manuell*: feste Helligkeit (Schieberegler oder wie bisher Taste 1)
  * *Auto*: Helligkeit folgt dem LDR an A0. Einstellbar sind die Helligkeit bei Dunkelheit und bei Tageslicht sowie die Sensorwerte für „dunkel“ und „hell“ (Schaltfläche *aktuell* übernimmt den momentanen Messwert zur Kalibrierung)
* NTP-Server und Zeitzone (Sommer-/Winterzeit automatisch)
* Statische IP / DHCP (wirksam nach Neustart)
* optionaler Passwortschutz (Benutzer `admin`)
* Neustart und „WLAN neu einrichten“ (startet beim nächsten Boot den AP-Modus)

Zusätzlich zeigt die Seite Status (Uhrzeit, WLAN, aktuelle Werte, Sensorwert, Helligkeit).

Daten sofort neu laden: im Webinterface oder wie bisher per UDP-Paket `update` an Port 6610.

## Bereitstellung der Daten
Der Wemos ruft zyklisch die Daten von der URL ab.
Die anzuzeigenden Werte sind als plain text, ohne jegliche Formatierung, nur mit einem **Semikolon getrennt** zu liefern und der **gesamte String muss in Anführungszeichen eingeschlossen sein.**
Die Rückgabe des HTTP-Requests sieht bspw. so aus: "Text1;Text2;Text3;Textn"

Die Daten können auch aus einer HomeMatic Systemvariable vom Typ "Zeichenkette" abgerufen werden.<br>
Dafür muss bei URL eingegeben werden:<br>
`http://1.2.3.4:8181/a.exe?ret=dom.GetObject(%22SV_Matrix%22).State()`<br>
wobei `1.2.3.4` durch die IP der CCU2 und `SV_Matrix` durch den Namen der Systemvariablen ersetzt werden müssen (die %22 müssen bestehen bleiben!).


*Sonderzeichen: Das Grad-Zeichen kann als Dollar ($) oder direkt als ° (UTF-8) übergeben werden.
Beispiel: "Luft: 12.5$C" wird dargestellt als "Luft: 12.5°C"*

### Eine weitere, detailliertere Anleitung (inkl. 3D Gehäuse-Vorlage) findet ihr auf [Michaels Blog]( https://www.schellenberger.biz/matrix-display-fuer-homematic-im-nachbau/).

## Anpassung der Anzahl der verwendeten DotMatrix-Module
Möchte man mehr/weniger Matrix-Module anschließen, so kann die Anzahl im Code leicht geändert werden.
In der Datei Config.h:
```C
#define MAX_DEVICES 8
```

## Gehäuse / Rahmen
...gibts z.B. hier:
- [Link](https://www.thingiverse.com/thing:2862875)
