#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <LittleFS.h>
#include <ArduinoJson.h>
#include "globals.h"
#include "sensor_manager.h"
#include "ConfigForm.h"
#include "WifiManager.h"
#include "APIManager.h"
// =====================================================
// CONFIGURATION
// =====================================================

#define RESET_BUTTON_PIN D1
#define CONFIG_FILE "/config.json"

// =====================================================
// SAVE CONFIG
// =====================================================

bool saveConfig() {

  DynamicJsonDocument doc(2048);

  doc["wifi_ssid"] = config.wifi_ssid;
  doc["wifi_password"] = config.wifi_password;

  doc["static_ip"] = config.static_ip;
  doc["gateway"] = config.gateway;
  doc["subnet"] = config.subnet;
  doc["dns"] = config.dns;

  doc["api_hostname"] = config.api_hostname;
  doc["api_username"] = config.api_username;
  doc["api_password"] = config.api_password;
  doc["api_device_id"] = config.api_device_id;

  doc["washing_work_name"] = config.washing_work_name;
  doc["current_status"] = config.current_status;
  doc["sensor_min_value"] = config.sensor_min_value;
  doc["sensor_max_value"] = config.sensor_max_value;

  doc["debug_enabled"] = config.debug_enabled;
  doc["device_event"] = config.device_event;

  File file = LittleFS.open(CONFIG_FILE, "w");

  if (!file) {
    debugLog("Failed to open config file for writing");
    return false;
  }

  serializeJsonPretty(doc, file);

  file.close();

  debugLog("Config saved successfully");

  return true;
}

// =====================================================
// LOAD CONFIG
// =====================================================

bool loadConfig() {

  if (!LittleFS.exists(CONFIG_FILE)) {

    debugLog("Config file does not exist");
    return false;
  }

  File file = LittleFS.open(CONFIG_FILE, "r");

  if (!file) {

    debugLog("Failed to open config file");
    return false;
  }

  DynamicJsonDocument doc(2048);

  DeserializationError error = deserializeJson(doc, file);

  file.close();

  if (error) {

    debugLog("Failed to parse config file");
    return false;
  }

  config.wifi_ssid = doc["wifi_ssid"].as<String>();
  config.wifi_password = doc["wifi_password"].as<String>();

  config.static_ip = doc["static_ip"].as<String>();
  config.gateway = doc["gateway"].as<String>();
  config.subnet = doc["subnet"].as<String>();
  config.dns = doc["dns"].as<String>();

  config.api_hostname = doc["api_hostname"].as<String>();
  config.api_username = doc["api_username"].as<String>();
  config.api_password = doc["api_password"].as<String>();
  config.api_device_id = doc["api_device_id"].as<String>();

  config.washing_work_name = doc["washing_work_name"].as<String>();
  config.current_status = doc["current_status"].as<String>();
  // config.device_event = doc["device_event"].as<String>();

  config.sensor_min_value = doc["sensor_min_value"] | 0;
  config.sensor_max_value = doc["sensor_max_value"] | 1024;

  config.debug_enabled = doc["debug_enabled"] | true;
  
  debugLog("Config loaded successfully");
  Serial.println("current_status");
  Serial.println(doc["current_status"].as<String>());

  Serial.println("config.current_status");
  Serial.println(config.current_status);

  Serial.println("config.api_username");
  Serial.println(config.api_username);
  return true;
}

// =====================================================
// DELETE CONFIG
// =====================================================

void deleteConfig() {

  if (LittleFS.exists(CONFIG_FILE)) {

    LittleFS.remove(CONFIG_FILE);

    Serial.println("Config deleted");
  }
}

// =====================================================
// FACTORY RESET
// =====================================================

void checkFactoryReset() {

  if (digitalRead(RESET_BUTTON_PIN) == LOW) {

    if (resetPressStart == 0) {
      resetPressStart = millis();
      Serial.println("Factory reset: hold button for 10 seconds...");
    }

    if (millis() - resetPressStart > 5000) {

      Serial.println("Factory reset triggered");

      autoReconnectEnabled = false;
      pendingApiRetry = false;
      deleteConfig();

      configLoaded = false;
      firstSetupMode = true;
      config.wifi_ssid = "";
      config.api_hostname = "";
      config.api_device_id = "";

      delay(1000);

      ESP.restart();
    }

  } else {

    resetPressStart = 0;
  }
}



// =====================================================
// AUTH CHECK
// =====================================================

bool checkAuth() {

  if (firstSetupMode) {
    return true;
  }

  if (!server.authenticate(config.api_username.c_str(), config.api_password.c_str())) {

    server.requestAuthentication();
    return false;
  }

  return true;
}

// =====================================================
// ROUTES
// =====================================================

void setupRoutes() {

  server.on("/api", HTTP_POST, []() {
    DynamicJsonDocument responseDoc(512);

    // Read raw JSON body
    String body = server.arg("plain");

    if (body == "") {
      responseDoc["success"] = false;
      responseDoc["message"] = "Empty request body";
      String response;
      serializeJsonPretty(responseDoc, response);
      server.send(400, "application/json", response);
      return;
    }

    DynamicJsonDocument doc(1024);
    DeserializationError error = deserializeJson(doc, body);

    if (error) {
      responseDoc["success"] = false;
      responseDoc["message"] = "Invalid JSON payload";

      String response;
      serializeJsonPretty(responseDoc, response);
      server.send(400, "application/json", response);
      return;
    }

    // Extract values
    String api_device_id = doc["api_device_id"] | "";
    String api_username = doc["api_username"] | "";
    String api_password = doc["api_password"] | "";
    String status = doc["status"] | "";
    String washing_work_name = doc["washing_work_name"] | "";

    // Validate required fields
    if (
      api_device_id == "" ||
      api_username == "" ||
      api_password == "" ||
      status == ""
    ) {

      responseDoc["success"] = false;
      responseDoc["message"] = "Missing required parameters";

      String response;
      serializeJsonPretty(responseDoc, response);

      server.send(400, "application/json", response);
      return;
    }

    // Authenticate
    bool authenticated = true;

    if (api_device_id != config.api_device_id) { authenticated = false; }

    if (api_username != config.api_username) { authenticated = false; }

    if (api_password != config.api_password) { authenticated = false; }

    if (!authenticated) {

      responseDoc["success"] = false;
      responseDoc["message"] = "Authentication failed";

      String response;
      serializeJsonPretty(responseDoc, response);

      server.send(401, "application/json", response);
      return;
    }

    // Update variables
    config.current_status = status;
    config.washing_work_name = washing_work_name;

    // Save persistently
    saveConfig();

    debugLog("API Status Updated");
    debugLog("Status: " + status);
    debugLog("Work Name: " + washing_work_name);

    responseDoc["success"] = true;
    responseDoc["message"] = "Device updated successfully";
    responseDoc["status"] = config.current_status;
    responseDoc["washing_work_name"] = config.washing_work_name;

    String response;
    serializeJsonPretty(responseDoc, response);
    server.send(200, "application/json", response);
    
  });

  server.on("/sensor", HTTP_GET, []() {
    DynamicJsonDocument doc(128);
    doc["value"] = currentSensorValue;
    String response;
    serializeJson(doc, response);
    server.send(200, "application/json", response);
  });

  server.on("/", HTTP_GET, []() {
    server.sendHeader("Location", "/admin", true);
    server.send(302, "text/plain", "");
  });

  server.on("/admin", HTTP_GET, []() {
    if (!checkAuth()) {
      return;
    }

    if (recoveryAPActive) {
      apIdleTimer = millis();
    }
    server.send(200, "text/html", htmlPage());
  });

  server.on("/save", HTTP_POST, []() {
    if (!checkAuth()) {
      return;
    }

    config.wifi_ssid = server.arg("wifi_ssid");
    config.wifi_password = server.arg("wifi_password");
    config.static_ip = server.arg("static_ip");
    config.gateway = server.arg("gateway");
    config.subnet = server.arg("subnet");
    config.dns = server.arg("dns");
    config.api_hostname = server.arg("api_hostname");
    config.api_username = server.arg("api_username");
    config.api_password = server.arg("api_password");
    config.api_device_id = server.arg("api_device_id");
    config.sensor_min_value = server.arg("sensor_min_value").toInt();
    config.sensor_max_value = server.arg("sensor_max_value").toInt();
    config.debug_enabled = server.arg("debug_enabled") == "1";
    // config.device_event = "save_configuration";
    saveConfig();

    server.send(200, "text/html",
      "<h2>Configuration Saved</h2>"
      "<p>Device will reboot in 2 seconds...</p>");

    delay(2000);

    ESP.restart();
  });

  server.on("/status", HTTP_GET, []() {
    DynamicJsonDocument doc(512);
    doc["connected"] = wifiConnected;
    doc["ip"] = WiFi.localIP().toString();
    doc["ssid"] = config.wifi_ssid;
    doc["status"] = config.current_status;
    doc["washing_work_name"] = config.washing_work_name;
    String response;
    serializeJsonPretty(doc, response);
    server.send(200, "application/json", response);
  });

  server.on("/reboot", HTTP_GET, []() {
    if (!checkAuth()) {
      return;
    }
    server.send(200, "text/html",
      "<h2>Rebooting...</h2>");
    // config.device_event = "ui_manual_reboot"
    delay(1000);
    ESP.restart();
  });

  server.begin();
  debugLog("Web server started");
}

// =====================================================
// SETUP
// =====================================================

void setup() {
  
  Serial.begin(115200);

  pinMode(RESET_BUTTON_PIN, INPUT_PULLUP);

  Serial.println();
  Serial.println("====================================");
  Serial.println("ESP8266 Laundry Machine Booting");
  Serial.println("====================================");

  if (!LittleFS.begin()) {
    Serial.println("LittleFS Mount Failed");
    return;
  }

  Serial.println("LittleFS Mounted");
  configLoaded = loadConfig();
  if (!configLoaded || config.wifi_ssid == "" || !isApiConfigured()) {
    firstSetupMode = true;
    autoReconnectEnabled = false;
    startSetupAP();
  } else {
    unsigned long connectStart = millis();
    connectToWiFi();
    if (WiFi.status() != WL_CONNECTED) {
      wifiFailSince = connectStart;
    }
  }
  Serial.print("wifiConnected: ");
  Serial.println(wifiConnected);

  Serial.print("before api config.current_status ");
  Serial.println(config.current_status);

  setupSensor();

  // config.device_event = "fresh_boot";
  if (wifiConnected == true && isApiConfigured()) {
    if (config.current_status == "washing") {
      // Only special-case washing: sensor decides outage vs NodeMCU-only restart
      bool stillWashing = observeWashLightOnBoot();

      if (stillWashing) {
        // Machine LED still on — NodeMCU restart only; skip API to avoid duplicate
        Serial.println("Boot: washing + light on — skip API (still in cycle)");
        spinActive = true;
      } else {
        // Machine idle after outage — close order in Odoo, status stays ready
        Serial.println("Boot: washing + no light — send ready (power_recovered)");
        config.device_event = "power_recovered";
        sendStatusToAPI("ready");
        saveConfig();
      }
    } else {
      Serial.println("sending api upon restart");
      sendStatusToAPI("");    // ready / loaded / etc. — unchanged resync
    }
  }

  setupRoutes();
}

// =====================================================
// LOOP
// =====================================================

void loop() {

  checkFactoryReset();
  server.handleClient();

  // Read sensor every 200ms only
  if (millis() - lastSensorRead > 200) {
    lastSensorRead = millis();
    currentSensorValue = analogRead(LDR_PIN);
  }

  // WiFi down: restart every 10s when fully configured (skip while reset button held)
  if (digitalRead(RESET_BUTTON_PIN) != LOW
      && configLoaded && !firstSetupMode && autoReconnectEnabled && config.wifi_ssid != ""
      && isApiConfigured()) {

    if (WiFi.status() == WL_CONNECTED) {
      wifiFailSince = 0;
      wifiConnected = true;
    } else {
      if (wifiFailSince == 0) {
        wifiFailSince = millis();
      }

      if (millis() - wifiFailSince >= recoveryAPDelay) {
        debugLog("Can't connect to WiFi. Restarting...");
        config.device_event = "ap_reconnect";
        saveConfig();
        ESP.restart();
      }
    }
  }

  // recovery AP idle timeout
  if (recoveryAPActive) {
    if (millis() - apIdleTimer > apIdleTimeout) {
      debugLog("Recovery AP timeout reached");
      WiFi.softAPdisconnect(true);
      recoveryAPActive = false;
      autoReconnectEnabled = true;
      debugLog("Recovery AP disabled");
      
      connectToWiFi();
    }
  }

  handleSpinSensor();
  // detect status changes
  if (spinStatusChanged && isApiConfigured()) {
    spinStatusChanged = false;
    if (spinActive) {
      Serial.println("SEND HTTP: SPIN ON");
      sendStatusToAPI("washing");
      saveConfig();
    } else {
      Serial.println("SEND HTTP: SPIN OFF");
      sendStatusToAPI("ready");
      saveConfig();
    }
  } else if (spinStatusChanged) {
    spinStatusChanged = false;
  }

  if (pendingApiRetry && isApiConfigured() && millis() >= nextApiRetryTime) {
      pendingApiRetry = false;
      Serial.println("Retrying API request...");
      Serial.println("Retry status: " + pendingStatusValue);
      sendStatusToAPI(pendingStatusValue);
  }

  yield();
}