#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>

#define FW_VERSION "2.0.0"

// ---------------------------------------------------------------------------
// Hardware
// ---------------------------------------------------------------------------
/*  HARDWARE_TYPE:
    PAROLA_HW,    ///< Use the Parola style hardware modules.
    GENERIC_HW,   ///< Use 'generic' style hardware modules commonly available.
    ICSTATION_HW, ///< Use ICStation style hardware module.
    FC16_HW       ///< Use FC-16 style hardware module.
*/
#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES   8
#define CLK_PIN       D5
#define DATA_PIN      D7
#define CS_PIN        D8

#define KEY1_PIN      D1   // Helligkeit (nur im manuellen Modus)
#define KEY2_PIN      D2   // Anzeigemodus
#define LDR_PIN       A0   // Lichtsensor (LDR)

#define MAX_VALUES        20
#define MAX_MESSAGE_LEN   128
#define INTENSITY_MAX     15

#define CONFIG_FILE       "/sysconf.json"
#define PORTAL_FLAG_FILE  "/startportal"

#define UDP_CONTROL_PORT  6610
#define HTTP_PORT         80

// ---------------------------------------------------------------------------
// Konfiguration
// ---------------------------------------------------------------------------
enum BrightnessMode : uint8_t {
  BRIGHTNESS_MANUAL = 0,
  BRIGHTNESS_AUTO   = 1
};

struct SysConfig {
  // Datenquelle / Anzeige
  char     url[256]       = "";
  uint32_t refreshSeconds = 60;
  uint16_t scrollPause    = 5;     // Sekunden je Zeile
  uint16_t scrollSpeed    = 25;    // ms je Animationsschritt (kleiner = schneller)

  // Helligkeit
  BrightnessMode brightnessMode = BRIGHTNESS_MANUAL;
  uint8_t  intensity      = 0;     // manuelle Helligkeit 0..15
  uint8_t  autoMin        = 0;     // Helligkeit bei Dunkelheit
  uint8_t  autoMax        = 15;    // Helligkeit bei Helligkeit
  uint16_t ldrDark        = 20;    // ADC-Wert, der "dunkel" entspricht
  uint16_t ldrBright      = 900;   // ADC-Wert, der "hell" entspricht

  // Zeit
  char     ntpServer[64]  = "ptbtime2.ptb.de";
  char     timezone[64]   = "CET-1CEST,M3.5.0,M10.5.0/3";

  // Netzwerk (0.0.0.0 = DHCP)
  char     ip[16]         = "0.0.0.0";
  char     netmask[16]    = "0.0.0.0";
  char     gw[16]         = "0.0.0.0";

  // Webinterface (leer = kein Passwortschutz, Benutzer "admin")
  char     webPassword[33] = "";
};

extern SysConfig config;

// ---------------------------------------------------------------------------
// ArduinoJson 6 / 7 kompatibel
// ---------------------------------------------------------------------------
#if ARDUINOJSON_VERSION_MAJOR >= 7
  #define JSON_DOC_STATIC(name, size)  JsonDocument name
  #define JSON_DOC_DYNAMIC(name, size) JsonDocument name
#else
  #define JSON_DOC_STATIC(name, size)  StaticJsonDocument<size> name
  #define JSON_DOC_DYNAMIC(name, size) DynamicJsonDocument name(size)
#endif
