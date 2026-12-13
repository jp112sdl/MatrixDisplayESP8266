// Helligkeitssteuerung
//  - Manuell: Helligkeit über Taste 1 bzw. Webinterface (wie bisher)
//  - Auto:    Helligkeit folgt dem Lichtsensor (LDR) an A0
//
// Verdrahtung LDR (Wemos D1 mini):
//   3V3 ---[ LDR ]---+--- A0
//                    |
//                  [10k]
//                    |
//   GND -------------+
// Je heller es ist, desto größer der ADC-Wert (0..1023).

#define LDR_SAMPLE_INTERVAL_MS  100
#define LDR_UPDATE_INTERVAL_MS  500
#define LDR_SMOOTHING           0.08f   // Glättungsfaktor (kleiner = träger)
#define LDR_HYSTERESIS          0.6f    // Helligkeitsstufen

float   ldrSmoothed      = -1;
uint16_t ldrRaw          = 0;
uint8_t currentIntensity = 0;

void applyIntensity(uint8_t level) {
  if (level > INTENSITY_MAX) level = INTENSITY_MAX;
  currentIntensity = level;
  P.setIntensity(level);
}

void initBrightness() {
  ldrRaw      = analogRead(LDR_PIN);
  ldrSmoothed = ldrRaw;
  if (config.brightnessMode == BRIGHTNESS_AUTO) {
    applyIntensity(lroundf(autoTargetIntensity()));
  } else {
    applyIntensity(config.intensity);
  }
}

// gewünschte Helligkeit (als Kommazahl) aus dem geglätteten LDR-Wert
float autoTargetIntensity() {
  float dark   = config.ldrDark;
  float bright = config.ldrBright;
  if (fabsf(bright - dark) < 1) return config.autoMax;

  float pos = (ldrSmoothed - dark) / (bright - dark);   // 0 = dunkel, 1 = hell
  if (pos < 0) pos = 0;
  if (pos > 1) pos = 1;
  return config.autoMin + pos * ((float)config.autoMax - (float)config.autoMin);
}

void handleBrightness() {
  static unsigned long lastSample = 0;
  static unsigned long lastUpdate = 0;
  unsigned long nowMs = millis();

  // Hinweis: analogRead nicht zu oft aufrufen, sonst leidet das WLAN
  if (nowMs - lastSample >= LDR_SAMPLE_INTERVAL_MS) {
    lastSample  = nowMs;
    ldrRaw      = analogRead(LDR_PIN);
    ldrSmoothed = (ldrSmoothed < 0) ? ldrRaw : ldrSmoothed + LDR_SMOOTHING * (ldrRaw - ldrSmoothed);
  }

  if (config.brightnessMode != BRIGHTNESS_AUTO) return;
  if (nowMs - lastUpdate < LDR_UPDATE_INTERVAL_MS) return;
  lastUpdate = nowMs;

  float target = autoTargetIntensity();
  if (fabsf(target - currentIntensity) >= LDR_HYSTERESIS) {
    uint8_t level = (uint8_t)lroundf(target);
    if (level != currentIntensity) {
      applyIntensity(level);
      Serial.printf("Auto intensity: %u (LDR %d)\n", level, (int)ldrSmoothed);
    }
  }
}

void setBrightnessMode(BrightnessMode mode, bool save) {
  config.brightnessMode = mode;
  if (mode == BRIGHTNESS_MANUAL) {
    applyIntensity(config.intensity);
  } else {
    applyIntensity(lroundf(autoTargetIntensity()));
  }
  Serial.printf("Brightness mode: %s\n", mode == BRIGHTNESS_AUTO ? "AUTO" : "MANUELL");
  if (save) saveSysConfig();
}

void setManualIntensity(uint8_t level, bool save) {
  if (level > INTENSITY_MAX) level = INTENSITY_MAX;
  config.intensity = level;
  if (config.brightnessMode == BRIGHTNESS_MANUAL) {
    applyIntensity(level);
  }
  Serial.printf("Set intensity to %u\n", level);
  if (save) saveSysConfig();
}
