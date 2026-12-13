// Zeit über die SNTP-Funktion des ESP8266-Cores.
// Sommer-/Winterzeit wird über den POSIX-TZ-String (config.timezone) geregelt.

void initTime() {
  configTime(config.timezone, config.ntpServer, "pool.ntp.org");
}

bool timeIsSet() {
  return time(nullptr) > 1600000000;   // nach 13.09.2020
}

void waitForTime(unsigned long timeoutMs) {
  unsigned long start = millis();
  while (!timeIsSet() && millis() - start < timeoutMs) {
    Serial.println(F("Waiting for time sync..."));
    delay(500);
  }
  if (!timeIsSet()) {
    Serial.println(F("NTP not synced yet, continuing"));
    showStatic("NTP FAILURE");
    delay(2000);
  } else {
    Serial.println(F("NTP time was set"));
  }
}

String currentTimeString() {
  if (!timeIsSet()) return F("--:-- Uhr");
  time_t now = time(nullptr);
  struct tm tmNow;
  localtime_r(&now, &tmNow);
  char buf[12];
  snprintf(buf, sizeof(buf), "%02d:%02d Uhr", tmNow.tm_hour, tmNow.tm_min);
  return String(buf);
}

String currentDateTimeString() {
  if (!timeIsSet()) return F("nicht synchronisiert");
  time_t now = time(nullptr);
  struct tm tmNow;
  localtime_r(&now, &tmNow);
  char buf[24];
  strftime(buf, sizeof(buf), "%d.%m.%Y %H:%M:%S", &tmNow);
  return String(buf);
}
