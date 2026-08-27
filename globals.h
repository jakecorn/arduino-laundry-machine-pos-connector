#ifndef GLOBALS_H
#define GLOBALS_H

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

#define LDR_PIN A0
// =====================================================
// STRUCT
// =====================================================

struct DeviceConfig {

  // WiFi
  String wifi_ssid;
  String wifi_password;

  // Static IP
  String static_ip;
  String gateway;
  String subnet;
  String dns;

  // API
  String api_hostname;
  String api_username;
  String api_password;
  String api_device_id;

  // Machine Status
  String washing_work_name;
  String current_status;
  String device_event;
  // Sensor
  int sensor_min_value;
  int sensor_max_value;

  // Debug
  bool debug_enabled;
};

// =====================================================
// GLOBAL OBJECTS
// =====================================================

extern DeviceConfig config;

extern ESP8266WebServer server;

// =====================================================
// GLOBAL FLAGS
// =====================================================

extern bool configLoaded;
extern bool firstSetupMode;
extern bool wifiConnected;

// =====================================================
// TIMERS
// =====================================================

extern unsigned long resetPressStart;
extern unsigned long wifiReconnectTimer;
extern unsigned long wifiFailSince;

extern unsigned long apIdleTimer;

// =====================================================
// AP / WIFI STATES
// =====================================================

extern bool recoveryAPActive;
extern bool autoReconnectEnabled;

// =====================================================
// CONFIGURABLE TIMERS
// =====================================================

extern unsigned long recoveryAPDelay;
extern unsigned long apIdleTimeout;

// =====================================================
// SENSOR STATES
// =====================================================

extern bool spinActive;
extern bool spinStatusChanged;

extern int currentSensorValue;
extern unsigned long lastSensorRead;

void debugLog(String message);
bool isApiConfigured();
void checkFactoryReset();
void sendStatusToAPI(String statusValue);
extern  bool pendingApiRetry;
extern unsigned long nextApiRetryTime;
extern String pendingStatusValue;

#endif