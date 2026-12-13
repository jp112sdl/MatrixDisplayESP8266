/*
   MatrixDisplayESP8266
   Laufschrift-Anzeige (MAX7219 Dot-Matrix) für Wemos D1 mini

   Benötigte Bibliotheken:
     - MD_Parola / MD_MAX72XX (MajicDesigns)
     - ArduinoJson (Version 6 oder 7)
   ESP8266 Arduino Core >= 3.0
*/

#include "Config.h"
#include <MD_Parola.h>
#include <MD_MAX72xx.h>
#include <SPI.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#include <WiFiUdp.h>
#include <LittleFS.h>
#include <ArduinoOTA.h>
#include <time.h>
#include "WM.h"

SysConfig config;

MD_Parola P = MD_Parola(HARDWARE_TYPE, DATA_PIN, CLK_PIN, CS_PIN, MAX_DEVICES);

const textEffect_t   scrollEffectIn  = PA_SCROLL_LEFT;
const textEffect_t   scrollEffectOut = PA_SCROLL_UP;
const textPosition_t scrollAlign     = PA_CENTER;

uint8_t degC[]  = {5, 6, 15, 9, 15, 6};
uint8_t line[]  = {4, 0, 8, 8, 8};
uint8_t block[] = {3, 255, 255, 255};
uint8_t heart[] = {5, 28, 62, 124, 62, 28};

char     curMessage[MAX_MESSAGE_LEN];
String   valueArray[MAX_VALUES];
uint8_t  valueCount   = 0;
int      displayIndex = -1;   // Automatik: Index des aktuell angezeigten Wertes, valueCount = Uhrzeit
uint8_t  modeCnt      = 0;    // 0 = Automatik, 1..valueCount = fester Wert, valueCount+1 = Uhrzeit

unsigned long lastFetchMillis = 0;
bool          fetchRequested  = true;
String        lastFetchResult = "";

bool startWifiManager = false;   // wird von WifiManager.ino verwendet
bool shouldSaveConfig = false;
bool wifiManagerDebugOutput = true;

WiFiUDP          CNTRLudp;
ESP8266WebServer server(HTTP_PORT);
String           hostName;

// Tasten
struct Button {
  uint8_t       pin;
  bool          pressed;
  unsigned long lastChange;
};
Button key1 = {KEY1_PIN, false, 0};
Button key2 = {KEY2_PIN, false, 0};

// ---------------------------------------------------------------------------

void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.println(F("MatrixDisplayESP8266 v" FW_VERSION));

  pinMode(KEY1_PIN, INPUT_PULLUP);
  pinMode(KEY2_PIN, INPUT_PULLUP);

  P.begin();
  P.setIntensity(0);
  P.displayClear();
  P.displaySuspend(false);
  P.addChar('$', degC);
  P.addChar('-', line);
  P.addChar('_', block);
  P.addChar('?', heart);
  showStatic("Starte...");

  if (digitalRead(KEY1_PIN) == LOW || digitalRead(KEY2_PIN) == LOW) {
    startWifiManager = true;
  }

  if (!initFileSystem()) {
    Serial.println(F("Failed to mount file system"));
  }
  if (!loadSysConfig()) {
    Serial.println(F("Failed to load config"));
    if (WiFi.SSID().length() == 0) {
      // keine WLAN-Zugangsdaten: Konfigurationsportal öffnen
      startWifiManager = true;
    } else {
      // WLAN bekannt: mit Standardwerten starten, Einstellungen per Webinterface
      Serial.println(F("Using default config, configure via web interface"));
      saveSysConfig();
    }
  } else {
    Serial.println(F("Config loaded"));
  }
  if (consumePortalFlag()) {
    Serial.println(F("Config portal requested via web interface"));
    startWifiManager = true;
  }

  String chipId = String(ESP.getChipId(), HEX);
  chipId.toUpperCase();
  hostName = "DotMatrix-" + chipId;

  initBrightness();

  if (!doWifiConnect()) {
    Serial.println(F("WiFi connect failed, restarting"));
    delay(1000);
    ESP.restart();
  }
  WiFi.setAutoReconnect(true);
  WiFi.persistent(false);

  Serial.print(F("IP: "));
  Serial.println(WiFi.localIP());

  CNTRLudp.begin(UDP_CONTROL_PORT);
  initTime();
  startOTAhandling();     // startet auch mDNS
  setupWebServer();
  MDNS.addService("http", "tcp", HTTP_PORT);

  showStatic(WiFi.localIP().toString().c_str());
  delay(2000);

  waitForTime(10000);

  P.displayClear();
  strlcpy(curMessage, "", sizeof(curMessage));
  P.displayText(curMessage, scrollAlign, config.scrollSpeed, config.scrollPause * 1000UL, scrollEffectIn, scrollEffectOut);
}

void loop() {
  ArduinoOTA.handle();
  MDNS.update();
  handleWebServer();

  handleButtons();
  handleBrightness();
  checkWifi();

  String udpMessage = handleUDP();
  if (udpMessage == "update") fetchRequested = true;

  if (config.url[0] != '\0' &&
      (fetchRequested || millis() - lastFetchMillis > config.refreshSeconds * 1000UL)) {
    fetchRequested = false;
    fetchValues();
    lastFetchMillis = millis();
  }

  updateDisplay();
}

// ---------------------------------------------------------------------------
// Anzeige
// ---------------------------------------------------------------------------

void showStatic(const char* text) {
  static char buf[MAX_MESSAGE_LEN];
  strlcpy(buf, text, sizeof(buf));
  P.displayText(buf, PA_LEFT, 25, 10, PA_PRINT, PA_PRINT);
  P.displayAnimate();
}

void updateDisplay() {
  if (modeCnt == 0) {
    if (P.displayAnimate()) {
      // Reihenfolge: Wert 1 .. Wert n, Uhrzeit, Wert 1 ...
      displayIndex++;
      if (displayIndex > valueCount) displayIndex = 0;
      if (displayIndex < valueCount) {
        strlcpy(curMessage, valueArray[displayIndex].c_str(), sizeof(curMessage));
      } else {
        strlcpy(curMessage, currentTimeString().c_str(), sizeof(curMessage));
      }
      P.displayReset();
      P.displayText(curMessage, scrollAlign, config.scrollSpeed, config.scrollPause * 1000UL, scrollEffectIn, scrollEffectOut);
    }
  } else {
    if (modeCnt <= valueCount) {
      strlcpy(curMessage, valueArray[modeCnt - 1].c_str(), sizeof(curMessage));
    } else {
      strlcpy(curMessage, currentTimeString().c_str(), sizeof(curMessage));
    }
    P.displayText(curMessage, PA_CENTER, config.scrollSpeed, 10, PA_PRINT, PA_PRINT);
    P.displayAnimate();
  }
}

void nextDisplayMode() {
  modeCnt++;
  if (modeCnt > valueCount + 1) modeCnt = 0;
  if (modeCnt == 0) {
    displayIndex = -1;
    P.displayClear();
    P.displayReset();
  }
  Serial.printf("Mode: %u\n", modeCnt);
}

// ---------------------------------------------------------------------------
// Tasten
// ---------------------------------------------------------------------------

bool buttonPressed(Button& b) {
  bool down = digitalRead(b.pin) == LOW;
  if (down != b.pressed && millis() - b.lastChange > 50) {
    b.pressed    = down;
    b.lastChange = millis();
    return down;   // nur die fallende Flanke meldet einen Tastendruck
  }
  return false;
}

void handleButtons() {
  if (buttonPressed(key1)) {
    if (config.brightnessMode == BRIGHTNESS_MANUAL) {
      uint8_t i = config.intensity + 2;
      if (i > 14) i = 0;
      setManualIntensity(i, true);
    } else {
      Serial.println(F("Key1 ignored: brightness mode is AUTO"));
    }
  }
  if (buttonPressed(key2)) {
    nextDisplayMode();
  }
}

// ---------------------------------------------------------------------------
// Daten holen
// ---------------------------------------------------------------------------

void fetchValues() {
  Serial.println(F("Fetching data from URL..."));
  String valueString = loadDataFromURL();
  lastFetchResult = valueString;

  valueCount = 0;
  int start = 0;
  while (valueCount < MAX_VALUES && start <= (int)valueString.length()) {
    int sep = valueString.indexOf(';', start);
    if (sep < 0) sep = valueString.length();
    String part = valueString.substring(start, sep);
    if (part.length() > 0) {
      valueArray[valueCount++] = part;
    }
    start = sep + 1;
  }
  if (modeCnt > valueCount + 1) modeCnt = 0;
}

String loadDataFromURL() {
  if (WiFi.status() != WL_CONNECTED) {
    return " WLAN ERROR ";
  }

  String urlStr = String(config.url);

  WiFiClient client;

  HTTPClient http;
  http.setTimeout(3000);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

  Serial.println("getState url: " + urlStr);
  if (!http.begin(client, urlStr)) {
    return " URL ERROR ";
  }

  int httpCode = http.GET();
  String payload;
  if (httpCode == HTTP_CODE_OK) {
    payload = http.getString();
  } else {
    Serial.printf("HTTP %s fail: %d\n", config.url, httpCode);
    http.end();
    return " HTTP ERROR ";
  }
  http.end();

  payload.trim();
  if (payload.indexOf("</ret>") > 0) {
    payload = payload.substring(payload.indexOf("<ret>") + 5, payload.indexOf("</ret>"));
  }
  if (payload.length() >= 2 && payload.startsWith("\"") && payload.endsWith("\"")) {
    payload = payload.substring(1, payload.length() - 1);
  }
  // UTF-8 Gradzeichen in das Sonderzeichen '$' des Fonts umsetzen
  payload.replace("\xC2\xB0", "$");

  Serial.println("getState payload = " + payload);
  return payload;
}

// ---------------------------------------------------------------------------
// WLAN-Überwachung
// ---------------------------------------------------------------------------

void checkWifi() {
  static unsigned long disconnectedSince = 0;
  if (WiFi.status() == WL_CONNECTED) {
    disconnectedSince = 0;
    return;
  }
  if (disconnectedSince == 0) {
    disconnectedSince = millis();
    Serial.println(F("WiFi connection lost"));
  } else if (millis() - disconnectedSince > 5UL * 60UL * 1000UL) {
    Serial.println(F("WiFi lost for 5 minutes, restarting"));
    ESP.restart();
  }
}

String uptimeString() {
  unsigned long s = millis() / 1000;
  char buf[32];
  snprintf(buf, sizeof(buf), "%lud %02lu:%02lu:%02lu", s / 86400, (s / 3600) % 24, (s / 60) % 60, s % 60);
  return String(buf);
}
