#include "globals.h"

// =====================================================
// GLOBAL OBJECTS
// =====================================================

DeviceConfig config;

ESP8266WebServer server(80);

// =====================================================
// GLOBAL FLAGS
// =====================================================

bool configLoaded = false;
bool firstSetupMode = false;
bool wifiConnected = false;

// =====================================================
// TIMERS
// =====================================================

unsigned long resetPressStart = 0;
unsigned long wifiReconnectTimer = 0;
unsigned long wifiFailSince = 0;

unsigned long apIdleTimer = 0;

// =====================================================
// AP / WIFI STATES
// =====================================================

bool recoveryAPActive = false;
bool autoReconnectEnabled = true;

// =====================================================
// CONFIGURABLE TIMERS
// =====================================================

unsigned long recoveryAPDelay = 10000;
unsigned long apIdleTimeout = 60000;
unsigned long lastSensorRead = 0;

int currentSensorValue = 0;
bool pendingApiRetry = false;
unsigned long nextApiRetryTime = 0;
String pendingStatusValue = "";

void debugLog(String message) {
  if (config.debug_enabled || !configLoaded) {
    Serial.println(message);
  }
}

bool isApiConfigured() {
  return configLoaded
      && !firstSetupMode
      && config.api_hostname.length() > 0
      && config.api_device_id.length() > 0;
}