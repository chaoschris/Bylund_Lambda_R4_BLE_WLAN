#ifndef WIFI_WEB_PORTAL_H
#define WIFI_WEB_PORTAL_H

// Prevent conflicts with third-party NetworkProfile library
#define NETWORK_PROFILE_DNS_SERVER_COUNT 1

#include <WiFiS3.h>
#include <EEPROM.h>

// ==========================================
// WiFi & EEPROM Configuration
// ==========================================
struct WifiConfig {
  uint32_t magic;       // Validation marker
  uint8_t mode;         // 0 = Access Point (AP), 1 = Existing WiFi (STA)
  char ssid[33];        // Max 32 chars + null terminator
  char pass[65];        // Max 64 chars + null terminator
};

WifiConfig config;
const uint32_t CONFIG_MAGIC = 0x4C414D42; // "LAMB"
WiFiServer server(80);
String serialBuffer = "";

// ==========================================
// EEPROM Load / Save Functions
// ==========================================
void saveConfig() {
  config.magic = CONFIG_MAGIC;
  EEPROM.put(0, config);
  Serial.println(F("[OK] Konfiguration dauerhaft im EEPROM gespeichert."));
}

void loadConfig() {
  EEPROM.get(0, config);
  if (config.magic != CONFIG_MAGIC) {
    config.mode = 0;
    strcpy(config.ssid, "Lambda-Sensor");
    strcpy(config.pass, "12345678");
    saveConfig();
  }
}

// ==========================================
// WiFi Initialization (AP or STA)
// ==========================================
void startWiFi() {
  WiFi.disconnect();
  delay(200);

  if (config.mode == 1) {
    Serial.print(F("Verbinde mit WLAN: "));
    Serial.println(config.ssid);
    WiFi.begin(config.ssid, config.pass);

    unsigned long startAttempt = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 15000) {
      delay(500);
      Serial.print(".");
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
      Serial.println(F("[OK] WLAN verbunden!"));
      Serial.print(F("Webserver erreichbar unter: http://"));
      Serial.println(WiFi.localIP());
      server.begin();
      return;
    } else {
      Serial.println(F("[FEHLER] WLAN-Verbindung fehlgeschlagen. Wechsle in Fallback-AP..."));
    }
  }

  const char* apSsid = (config.mode == 0 && strlen(config.ssid) > 0) ? config.ssid : "Lambda-Sensor";
  const char* apPass = (config.mode == 0 && strlen(config.pass) >= 8) ? config.pass : "12345678";

  Serial.print(F("Starte Access Point: "));
  Serial.println(apSsid);

  int status = WiFi.beginAP(apSsid, apPass);
  if (status != WL_AP_LISTENING) {
    Serial.println(F("[FEHLER] Access Point konnte nicht gestartet werden!"));
  } else {
    delay(1000);
    Serial.println(F("[OK] Access Point aktiv!"));
    Serial.print(F("Passwort: "));
    Serial.println(apPass);
    Serial.print(F("Webserver erreichbar unter: http://"));
    Serial.println(WiFi.localIP());
    server.begin();
  }
}

// ==========================================
// Serial USB Configuration Menu
// ==========================================
void printSerialHelp() {
  Serial.println(F("\n================================================"));
  Serial.println(F("   Lambda Sensor - WLAN Konfigurations-Konsole  "));
  Serial.println(F("================================================"));
  Serial.println(F("Befehle (im Seriellen Monitor mit 'Neue Zeile' senden):"));
  Serial.println(F("  HELP                -> Diese Hilfe anzeigen"));
  Serial.println(F("  STATUS              -> Aktuellen Modus, SSID & IP anzeigen"));
  Serial.println(F("  SCAN                -> Verfuegbare WLAN-Netzwerke suchen"));
  Serial.println(F("  MODE AP             -> Standalone Access Point aktivieren"));
  Serial.println(F("  MODE STA            -> Verbindung mit bestehendem WLAN aktivieren"));
  Serial.println(F("  SSID <Name>         -> WLAN-Namen setzen (z.B. SSID MeinRouter)"));
  Serial.println(F("  PASS <Passwort>     -> Passwort setzen (min. 8 Zeichen fuer AP)"));
  Serial.println(F("  SAVE                -> Einstellungen speichern & WLAN neu starten"));
  Serial.println(F("  RESET               -> Werkseinstellungen (AP: Lambda-Sensor)"));
  Serial.println(F("================================================\n"));
}

void scanNetworks() {
  Serial.println(F("Suche nach WLAN-Netzwerken..."));
  int numSsid = WiFi.scanNetworks();
  if (numSsid <= 0) {
    Serial.println(F("Keine Netzwerke gefunden."));
    return;
  }
  Serial.print(numSsid);
  Serial.println(F(" Netzwerke gefunden:"));
  for (int i = 0; i < numSsid; i++) {
    Serial.print(F("  "));
    Serial.print(i + 1);
    Serial.print(F(") "));
    Serial.print(WiFi.SSID(i));
    Serial.print(F(" (Signal: "));
    Serial.print(WiFi.RSSI(i));
    Serial.println(F(" dBm)"));
  }
  Serial.println();
}

void handleSerialConfig() {
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      serialBuffer.trim();
      if (serialBuffer.length() > 0) {
        if (serialBuffer.equalsIgnoreCase("HELP")) {
          printSerialHelp();
        } 
        else if (serialBuffer.equalsIgnoreCase("STATUS")) {
          Serial.println(F("--- Aktueller WLAN-Status ---"));
          Serial.print(F("Modus: "));
          Serial.println(config.mode == 0 ? "Access Point (AP)" : "WLAN-Client (STA)");
          Serial.print(F("SSID:  "));
          Serial.println(config.ssid);
          Serial.print(F("IP:    "));
          Serial.println(WiFi.localIP());
          Serial.println(F("-----------------------------"));
        } 
        else if (serialBuffer.equalsIgnoreCase("SCAN")) {
          scanNetworks();
        }
        else if (serialBuffer.equalsIgnoreCase("MODE AP")) {
          config.mode = 0;
          Serial.println(F("Modus auf Access Point (AP) gesetzt. Mit 'SAVE' uebernehmen."));
        } 
        else if (serialBuffer.equalsIgnoreCase("MODE STA")) {
          config.mode = 1;
          Serial.println(F("Modus auf WLAN-Client (STA) gesetzt. Mit 'SAVE' uebernehmen."));
        } 
        else if (serialBuffer.startsWith("SSID ") || serialBuffer.startsWith("ssid ")) {
          String newSsid = serialBuffer.substring(5);
          newSsid.trim();
          newSsid.toCharArray(config.ssid, sizeof(config.ssid));
          Serial.print(F("Neue SSID gesetzt: "));
          Serial.println(config.ssid);
        } 
        else if (serialBuffer.startsWith("PASS ") || serialBuffer.startsWith("pass ")) {
          String newPass = serialBuffer.substring(5);
          newPass.trim();
          newPass.toCharArray(config.pass, sizeof(config.pass));
          Serial.println(F("Neues Passwort gesetzt. Mit 'SAVE' uebernehmen."));
        } 
        else if (serialBuffer.equalsIgnoreCase("SAVE")) {
          saveConfig();
          startWiFi();
        }
        else if (serialBuffer.equalsIgnoreCase("RESET")) {
          config.magic = 0;
          loadConfig();
          startWiFi();
        }
        else {
          Serial.println(F("Unbekannter Befehl. Sende 'HELP' fuer eine Befehlsliste."));
        }
      }
      serialBuffer = "";
    } else {
      serialBuffer += c;
    }
  }
}

// Include Part 2b (Webserver & SVG Gauges)
#include "WebDashboard.h"

// ==========================================
// Initialization Wrapper for setup()
// ==========================================
void initWifiPortal() {
  loadConfig();
  printSerialHelp();
  startWiFi();
}

#endif
