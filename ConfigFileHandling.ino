// Konfiguration wird in LittleFS gespeichert.
// Ältere Firmware-Versionen nutzten SPIFFS: deren Konfiguration wird beim
// ersten Start einmalig übernommen und das Dateisystem auf LittleFS umgestellt.

static bool readConfigFrom(fs::FS& fs);

bool initFileSystem() {
  LittleFSConfig lfsCfg;
  lfsCfg.setAutoFormat(false);
  LittleFS.setConfig(lfsCfg);
  if (LittleFS.begin()) {
    return true;
  }

  Serial.println(F("LittleFS not mounted, trying to migrate from SPIFFS..."));
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
  bool migrated = false;
  SPIFFSConfig spiffsCfg;
  spiffsCfg.setAutoFormat(false);
  SPIFFS.setConfig(spiffsCfg);
  if (SPIFFS.begin()) {
    migrated = readConfigFrom(SPIFFS);
    SPIFFS.end();
  }
#pragma GCC diagnostic pop

  Serial.println(F("Formatting LittleFS..."));
  if (!LittleFS.format() || !LittleFS.begin()) {
    return false;
  }
  if (migrated) {
    Serial.println(F("Old SPIFFS configuration migrated"));
    saveSysConfig();
  }
  return true;
}

// Zahl aus altem (String) oder neuem (Zahl) Format lesen
static bool readLong(JsonVariantConst v, long& target) {
  if (v.isNull()) return false;
  if (v.is<const char*>()) {
    const char* s = v.as<const char*>();
    if (!s || !*s) return false;
    target = atol(s);
  } else {
    target = v.as<long>();
  }
  return true;
}

static void readString(JsonVariantConst v, char* target, size_t size) {
  if (v.is<const char*>()) {
    strlcpy(target, v.as<const char*>(), size);
  }
}

static uint8_t clampIntensity(int v) {
  if (v < 0) return 0;
  if (v > INTENSITY_MAX) return INTENSITY_MAX;
  return (uint8_t)v;
}

static bool readConfigFrom(fs::FS& fs) {
  File configFile = fs.open(CONFIG_FILE, "r");
  if (!configFile) {
    Serial.println(F("Failed to open config file"));
    return false;
  }
  if (configFile.size() > 2048) {
    Serial.println(F("Config file size is too large"));
    configFile.close();
    return false;
  }

  JSON_DOC_STATIC(doc, 2048);
  DeserializationError error = deserializeJson(doc, configFile);
  configFile.close();
  if (error) {
    Serial.print(F("loadSysConfig JSON DeserializationError: "));
    Serial.println(error.c_str());
    return false;
  }
  serializeJson(doc, Serial);
  Serial.println();

  readString(doc["url"],         config.url,         sizeof(config.url));
  readString(doc["ip"],          config.ip,          sizeof(config.ip));
  readString(doc["netmask"],     config.netmask,     sizeof(config.netmask));
  readString(doc["gw"],          config.gw,          sizeof(config.gw));
  readString(doc["ntpServer"],   config.ntpServer,   sizeof(config.ntpServer));
  readString(doc["timezone"],    config.timezone,    sizeof(config.timezone));
  readString(doc["webPassword"], config.webPassword, sizeof(config.webPassword));

  long v;
  if (readLong(doc["refreshSeconds"], v)) config.refreshSeconds = constrain(v, 5, 86400);
  if (readLong(doc["scrollPause"], v))    config.scrollPause    = constrain(v, 0, 600);
  if (readLong(doc["scrollSpeed"], v))    config.scrollSpeed    = constrain(v, 1, 1000);
  if (readLong(doc["ldrDark"], v))        config.ldrDark        = constrain(v, 0, 1024);
  if (readLong(doc["ldrBright"], v))      config.ldrBright      = constrain(v, 0, 1024);
  if (readLong(doc["intensity"], v))      config.intensity      = clampIntensity(v);
  if (readLong(doc["autoMin"], v))        config.autoMin        = clampIntensity(v);
  if (readLong(doc["autoMax"], v))        config.autoMax        = clampIntensity(v);
  if (readLong(doc["brightnessMode"], v))
    config.brightnessMode = (v == BRIGHTNESS_AUTO) ? BRIGHTNESS_AUTO : BRIGHTNESS_MANUAL;

  return true;
}

bool loadSysConfig() {
  return readConfigFrom(LittleFS);
}

bool saveSysConfig() {
  JSON_DOC_STATIC(doc, 2048);

  doc["url"]            = config.url;
  doc["refreshSeconds"] = config.refreshSeconds;
  doc["scrollPause"]    = config.scrollPause;
  doc["scrollSpeed"]    = config.scrollSpeed;
  doc["brightnessMode"] = (uint8_t)config.brightnessMode;
  doc["intensity"]      = config.intensity;
  doc["autoMin"]        = config.autoMin;
  doc["autoMax"]        = config.autoMax;
  doc["ldrDark"]        = config.ldrDark;
  doc["ldrBright"]      = config.ldrBright;
  doc["ntpServer"]      = config.ntpServer;
  doc["timezone"]       = config.timezone;
  doc["ip"]             = config.ip;
  doc["netmask"]        = config.netmask;
  doc["gw"]             = config.gw;
  doc["webPassword"]    = config.webPassword;

  File configFile = LittleFS.open(CONFIG_FILE, "w");
  if (!configFile) {
    Serial.println(F("Failed to open config file for writing"));
    return false;
  }
  serializeJson(doc, configFile);
  configFile.close();
  Serial.println(F("Config saved"));
  return true;
}

// Flag-Datei: beim nächsten Start das Konfigurationsportal (AP-Modus) öffnen
void requestConfigPortal() {
  File f = LittleFS.open(PORTAL_FLAG_FILE, "w");
  if (f) {
    f.print("1");
    f.close();
  }
}

bool consumePortalFlag() {
  if (!LittleFS.exists(PORTAL_FLAG_FILE)) return false;
  LittleFS.remove(PORTAL_FLAG_FILE);
  return true;
}
