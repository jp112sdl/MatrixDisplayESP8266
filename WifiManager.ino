static bool parseIp(const char* str, IPAddress& out) {
  return str && *str && out.fromString(str) && out != IPAddress(0, 0, 0, 0);
}

bool doWifiConnect() {
  String _ssid = WiFi.SSID();
  String _psk  = WiFi.psk();

  Serial.println("SSID = " + _ssid);

  WiFi.hostname(hostName);

  IPAddress ipAddr, netmaskAddr, gwAddr;
  bool staticIp = parseIp(config.ip, ipAddr);
  parseIp(config.netmask, netmaskAddr);
  parseIp(config.gw, gwAddr);

  if (!startWifiManager && _ssid != "" && _psk != "") {
    Serial.println(F("Connecting WLAN the classic way..."));
    WiFi.mode(WIFI_STA);
    if (staticIp) {
      WiFi.config(ipAddr, gwAddr, netmaskAddr, gwAddr);
    }
    WiFi.begin(_ssid.c_str(), _psk.c_str());
    int waitCounter = 0;
    while (WiFi.status() != WL_CONNECTED) {
      waitCounter++;
      Serial.print(".");
      if (waitCounter == 40) {
        return false;
      }
      delay(500);
    }
    Serial.println(F("Wifi Connected"));
    return true;
  }

  char refreshBuf[8], pauseBuf[8], speedBuf[8];
  snprintf(refreshBuf, sizeof(refreshBuf), "%u", config.refreshSeconds);
  snprintf(pauseBuf,   sizeof(pauseBuf),   "%u", config.scrollPause);
  snprintf(speedBuf,   sizeof(speedBuf),   "%u", config.scrollSpeed);
  const char* ipDefault      = staticIp ? config.ip      : "";
  const char* netmaskDefault = staticIp ? config.netmask : "";
  const char* gwDefault      = staticIp ? config.gw      : "";

  WiFiManager wifiManager;
  wifiManager.setDebugOutput(wifiManagerDebugOutput);
  wifiManager.setAPCallback(configModeCallback);
  wifiManager.setSaveConfigCallback(saveConfigCallback);
  WiFiManagerParameter custom_url("url", "Datenbezug URL", config.url, sizeof(config.url) - 1);
  WiFiManagerParameter custom_refreshSeconds("refreshSeconds", "URL alle xx Sekunden neu laden", refreshBuf, 7);
  WiFiManagerParameter custom_scrollPause("scrollPause", "Anzeigedauer je Zeile in Sekunden", pauseBuf, 7);
  WiFiManagerParameter custom_scrollSpeed("scrollSpeed", "Animationsgeschwindigkeit", speedBuf, 7);

  WiFiManagerParameter custom_text("<br/><br>Statische IP (wenn leer, dann DHCP):");
  WiFiManagerParameter custom_ip("custom_ip", "IP-Adresse", ipDefault, 15);
  WiFiManagerParameter custom_netmask("custom_netmask", "Netzmaske", netmaskDefault, 15);
  WiFiManagerParameter custom_gw("custom_gw", "Gateway", gwDefault, 15);
  wifiManager.addParameter(&custom_url);
  wifiManager.addParameter(&custom_refreshSeconds);
  wifiManager.addParameter(&custom_scrollPause);
  wifiManager.addParameter(&custom_scrollSpeed);
  wifiManager.addParameter(&custom_text);
  wifiManager.addParameter(&custom_ip);
  wifiManager.addParameter(&custom_netmask);
  wifiManager.addParameter(&custom_gw);

  String apName = "DotMatrix-" + WiFi.macAddress();

  wifiManager.setConfigPortalTimeout(180);

  if (startWifiManager) {
    showStatic("Config-Mode");
    if (_ssid == "" || _psk == "") {
      wifiManager.resetSettings();
    } else {
      if (!wifiManager.startConfigPortal(apName.c_str())) {
        Serial.println(F("failed to connect and hit timeout"));
        delay(1000);
        ESP.restart();
      }
    }
  }

  if (staticIp) {
    wifiManager.setSTAStaticIPConfig(ipAddr, gwAddr, netmaskAddr);
  }

  if (!wifiManager.autoConnect(apName.c_str())) {
    return false;
  }

  Serial.println(F("Wifi Connected"));
  if (shouldSaveConfig) {
    IPAddress check;
    if (parseIp(custom_ip.getValue(), check)) {
      Serial.println(F("Custom IP Address is set!"));
      strlcpy(config.ip,      custom_ip.getValue(),      sizeof(config.ip));
      strlcpy(config.netmask, custom_netmask.getValue(), sizeof(config.netmask));
      strlcpy(config.gw,      custom_gw.getValue(),      sizeof(config.gw));
    } else {
      strlcpy(config.ip,      "0.0.0.0", sizeof(config.ip));
      strlcpy(config.netmask, "0.0.0.0", sizeof(config.netmask));
      strlcpy(config.gw,      "0.0.0.0", sizeof(config.gw));
    }
    long v;
    if ((v = atol(custom_refreshSeconds.getValue())) >= 5) config.refreshSeconds = v;
    if ((v = atol(custom_scrollPause.getValue())) >= 0)    config.scrollPause    = v;
    if ((v = atol(custom_scrollSpeed.getValue())) >= 1)    config.scrollSpeed    = v;
    strlcpy(config.url, custom_url.getValue(), sizeof(config.url));

    saveSysConfig();
    LittleFS.end();
    delay(100);
    ESP.restart();
  }
  return true;
}

void configModeCallback(WiFiManager *myWiFiManager) {
  Serial.println(F("AP-Mode active!"));
}

void saveConfigCallback() {
  Serial.println(F("Should save config"));
  shouldSaveConfig = true;
}
