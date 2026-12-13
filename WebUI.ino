// Webinterface zur Konfiguration im laufenden Betrieb
//
//   GET  /                 Webseite
//   GET  /api/status       Laufzeitwerte (JSON)
//   GET  /api/config       Konfiguration (JSON, ohne Passwort)
//   POST /api/config       Konfiguration speichern
//   POST /api/brightness   Helligkeitsmodus / -werte setzen (sofort wirksam)
//   POST /api/update       Daten sofort neu laden
//   POST /api/restart      Neustart
//   POST /api/portal       Neustart in das WLAN-Konfigurationsportal (AP-Modus)

#include "web_index.h"

unsigned long restartAt = 0;

static bool checkAuth() {
  if (config.webPassword[0] == '\0') return true;
  if (server.authenticate("admin", config.webPassword)) return true;
  server.requestAuthentication(BASIC_AUTH, "MatrixDisplay");
  return false;
}

static void sendJson(JsonDocument& doc, int code) {
  String out;
  serializeJson(doc, out);
  server.sendHeader(F("Cache-Control"), F("no-store"));
  server.send(code, F("application/json"), out);
}

static void sendOk(bool restartRequired) {
  JSON_DOC_STATIC(doc, 64);
  doc["ok"] = true;
  doc["restartRequired"] = restartRequired;
  sendJson(doc, 200);
}

static void sendError(const String& msg) {
  JSON_DOC_STATIC(doc, 256);
  doc["ok"] = false;
  doc["error"] = msg;
  sendJson(doc, 400);
}

// liest ein ganzzahliges Argument; false wenn nicht vorhanden oder ungültig
static bool argLong(const char* name, long minV, long maxV, long& out, String& err) {
  if (!server.hasArg(name)) return false;
  String s = server.arg(name);
  s.trim();
  char* end;
  long v = strtol(s.c_str(), &end, 10);
  if (s.length() == 0 || *end != '\0' || v < minV || v > maxV) {
    err = String(name) + ": Wert muss zwischen " + minV + " und " + maxV + " liegen";
    return false;
  }
  out = v;
  return true;
}

static bool argIp(const char* name, char* target, size_t size, String& err) {
  if (!server.hasArg(name)) return false;
  String s = server.arg(name);
  s.trim();
  if (s.length() == 0) s = "0.0.0.0";
  IPAddress tmp;
  if (!tmp.fromString(s)) {
    err = String(name) + ": ungültige IP-Adresse";
    return false;
  }
  if (strcmp(target, s.c_str()) == 0) return false;
  strlcpy(target, s.c_str(), size);
  return true;
}

static void handleRoot() {
  if (!checkAuth()) return;
  server.sendHeader(F("Cache-Control"), F("no-store"));
  server.send_P(200, PSTR("text/html; charset=utf-8"), WEB_INDEX_HTML);
}

static void handleStatus() {
  if (!checkAuth()) return;
  JSON_DOC_DYNAMIC(doc, 4096);
  doc["version"]   = FW_VERSION;
  doc["hostname"]  = hostName;
  doc["ip"]        = WiFi.localIP().toString();
  doc["ssid"]      = WiFi.SSID();
  doc["rssi"]      = WiFi.RSSI();
  doc["mac"]       = WiFi.macAddress();
  doc["uptime"]    = uptimeString();
  doc["freeHeap"]  = ESP.getFreeHeap();
  doc["time"]      = currentDateTimeString();
  doc["timeSync"]  = timeIsSet();

  doc["brightnessMode"] = config.brightnessMode == BRIGHTNESS_AUTO ? "auto" : "manual";
  doc["intensity"]      = currentIntensity;
  doc["ldrRaw"]         = ldrRaw;
  doc["ldrSmoothed"]    = (int)lroundf(ldrSmoothed);

  doc["displayMode"] = modeCnt;
  doc["lastFetch"]   = lastFetchResult;
  doc["lastFetchAgo"] = lastFetchMillis ? (long)((millis() - lastFetchMillis) / 1000) : -1;
#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonArray values = doc["values"].to<JsonArray>();
#else
  JsonArray values = doc.createNestedArray("values");
#endif
  for (uint8_t i = 0; i < valueCount; i++) values.add(valueArray[i]);
  sendJson(doc, 200);
}

static void handleGetConfig() {
  if (!checkAuth()) return;
  JSON_DOC_STATIC(doc, 1536);
  doc["url"]            = config.url;
  doc["refreshSeconds"] = config.refreshSeconds;
  doc["scrollPause"]    = config.scrollPause;
  doc["scrollSpeed"]    = config.scrollSpeed;
  doc["brightnessMode"] = config.brightnessMode == BRIGHTNESS_AUTO ? "auto" : "manual";
  doc["intensity"]      = config.intensity;
  doc["autoMin"]        = config.autoMin;
  doc["autoMax"]        = config.autoMax;
  doc["ldrDark"]        = config.ldrDark;
  doc["ldrBright"]      = config.ldrBright;
  doc["ntpServer"]      = config.ntpServer;
  doc["timezone"]       = config.timezone;
  bool dhcp = strcmp(config.ip, "0.0.0.0") == 0 || config.ip[0] == '\0';
  doc["ip"]             = dhcp ? "" : config.ip;
  doc["netmask"]        = dhcp ? "" : config.netmask;
  doc["gw"]             = dhcp ? "" : config.gw;
  doc["passwordSet"]    = config.webPassword[0] != '\0';
  sendJson(doc, 200);
}

static void handleSetConfig() {
  if (!checkAuth()) return;
  String err;
  long v;
  bool restartRequired = false;
  bool timeChanged = false;

  // zuerst alles prüfen, damit bei Fehlern nichts halb übernommen wird
  SysConfig c = config;

  if (server.hasArg("url")) {
    String s = server.arg("url");
    s.trim();
    if (s.length() > 0 && !s.startsWith("http://")) {
      return sendError(F("URL muss mit http:// beginnen"));
    }
    if (s.length() >= sizeof(c.url)) return sendError(F("URL ist zu lang"));
    strlcpy(c.url, s.c_str(), sizeof(c.url));
  }
  if (argLong("refreshSeconds", 5, 86400, v, err)) c.refreshSeconds = v;
  if (argLong("scrollPause", 0, 600, v, err))      c.scrollPause = v;
  if (argLong("scrollSpeed", 1, 1000, v, err))     c.scrollSpeed = v;

  if (server.hasArg("ntpServer")) {
    String s = server.arg("ntpServer");
    s.trim();
    if (s.length() == 0 || s.length() >= sizeof(c.ntpServer)) return sendError(F("NTP-Server ungültig"));
    if (strcmp(c.ntpServer, s.c_str()) != 0) timeChanged = true;
    strlcpy(c.ntpServer, s.c_str(), sizeof(c.ntpServer));
  }
  if (server.hasArg("timezone")) {
    String s = server.arg("timezone");
    s.trim();
    if (s.length() == 0 || s.length() >= sizeof(c.timezone)) return sendError(F("Zeitzone ungültig"));
    if (strcmp(c.timezone, s.c_str()) != 0) timeChanged = true;
    strlcpy(c.timezone, s.c_str(), sizeof(c.timezone));
  }

  if (argIp("ip", c.ip, sizeof(c.ip), err))                restartRequired = true;
  if (argIp("netmask", c.netmask, sizeof(c.netmask), err)) restartRequired = true;
  if (argIp("gw", c.gw, sizeof(c.gw), err))                restartRequired = true;
  if (strcmp(c.ip, "0.0.0.0") != 0 &&
      (strcmp(c.netmask, "0.0.0.0") == 0 || strcmp(c.gw, "0.0.0.0") == 0)) {
    return sendError(F("Für eine statische IP müssen auch Netzmaske und Gateway angegeben werden"));
  }

  if (server.hasArg("clearPassword") && server.arg("clearPassword") == "1") {
    c.webPassword[0] = '\0';
  } else if (server.hasArg("webPassword") && server.arg("webPassword").length() > 0) {
    if (server.arg("webPassword").length() >= sizeof(c.webPassword)) return sendError(F("Passwort zu lang (max. 32 Zeichen)"));
    strlcpy(c.webPassword, server.arg("webPassword").c_str(), sizeof(c.webPassword));
  }

  if (err.length() > 0) return sendError(err);

  bool urlChanged = strcmp(config.url, c.url) != 0;
  bool displayChanged = config.scrollPause != c.scrollPause || config.scrollSpeed != c.scrollSpeed;
  config = c;
  if (!saveSysConfig()) return sendError(F("Speichern fehlgeschlagen"));

  if (timeChanged) initTime();
  if (urlChanged) fetchRequested = true;
  if (displayChanged) {
    P.setSpeed(config.scrollSpeed);
    P.setPause(config.scrollPause * 1000UL);
  }
  sendOk(restartRequired);
}

static void handleBrightnessApi() {
  if (!checkAuth()) return;
  String err;
  long v;
  SysConfig c = config;
  bool modeGiven = false;
  BrightnessMode mode = config.brightnessMode;

  if (server.hasArg("mode")) {
    String m = server.arg("mode");
    if (m == "auto") mode = BRIGHTNESS_AUTO;
    else if (m == "manual") mode = BRIGHTNESS_MANUAL;
    else return sendError(F("mode muss 'auto' oder 'manual' sein"));
    modeGiven = true;
  }
  if (argLong("intensity", 0, INTENSITY_MAX, v, err)) c.intensity = v;
  if (argLong("autoMin", 0, INTENSITY_MAX, v, err))   c.autoMin = v;
  if (argLong("autoMax", 0, INTENSITY_MAX, v, err))   c.autoMax = v;
  if (argLong("ldrDark", 0, 1024, v, err))            c.ldrDark = v;
  if (argLong("ldrBright", 0, 1024, v, err))          c.ldrBright = v;
  if (err.length() > 0) return sendError(err);

  config.autoMin   = c.autoMin;
  config.autoMax   = c.autoMax;
  config.ldrDark   = c.ldrDark;
  config.ldrBright = c.ldrBright;
  setManualIntensity(c.intensity, false);
  setBrightnessMode(modeGiven ? mode : config.brightnessMode, false);
  saveSysConfig();
  sendOk(false);
}

static void handleUpdateApi() {
  if (!checkAuth()) return;
  fetchRequested = true;
  sendOk(false);
}

static void handleRestartApi() {
  if (!checkAuth()) return;
  sendOk(false);
  restartAt = millis() + 500;
}

static void handlePortalApi() {
  if (!checkAuth()) return;
  requestConfigPortal();
  sendOk(false);
  restartAt = millis() + 500;
}

void setupWebServer() {
  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/config", HTTP_GET, handleGetConfig);
  server.on("/api/config", HTTP_POST, handleSetConfig);
  server.on("/api/brightness", HTTP_POST, handleBrightnessApi);
  server.on("/api/update", HTTP_POST, handleUpdateApi);
  server.on("/api/restart", HTTP_POST, handleRestartApi);
  server.on("/api/portal", HTTP_POST, handlePortalApi);
  server.onNotFound([]() {
    server.send(404, F("text/plain"), F("Not found"));
  });
  server.begin();
  Serial.printf("Web server started: http://%s/ (http://%s.local/)\n",
                WiFi.localIP().toString().c_str(), hostName.c_str());
}

void handleWebServer() {
  server.handleClient();
  if (restartAt != 0 && (long)(millis() - restartAt) >= 0) {
    Serial.println(F("Restart requested via web interface"));
    showStatic("Neustart...");
    LittleFS.end();
    delay(100);
    ESP.restart();
  }
}
