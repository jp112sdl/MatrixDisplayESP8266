void startOTAhandling() {
  ArduinoOTA.onStart([]() {
    Serial.println(F("OTA: Start updating"));
    showStatic("Update...");
  });
  ArduinoOTA.onEnd([]() {
    Serial.println(F("\nOTA: End"));
  });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    Serial.printf("Progress: %u%%\r", (progress / (total / 100)));
  });
  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("Error[%u]: ", error);
    if (error == OTA_AUTH_ERROR) Serial.println(F("Auth Failed"));
    else if (error == OTA_BEGIN_ERROR) Serial.println(F("Begin Failed"));
    else if (error == OTA_CONNECT_ERROR) Serial.println(F("Connect Failed"));
    else if (error == OTA_RECEIVE_ERROR) Serial.println(F("Receive Failed"));
    else if (error == OTA_END_ERROR) Serial.println(F("End Failed"));
  });

  // Hostname wird auch für mDNS verwendet (http://<hostname>.local)
  ArduinoOTA.setHostname(hostName.c_str());
  ArduinoOTA.begin();
}
