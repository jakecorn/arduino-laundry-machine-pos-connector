#include "globals.h"
// =====================================================
// START DEFAULT AP
// =====================================================

void startSetupAP() {

  WiFi.mode(WIFI_AP_STA);

  IPAddress apIP(192, 168, 8, 254);
  IPAddress gateway(192, 168, 8, 254);
  IPAddress subnet(255, 255, 255, 0);

  WiFi.softAPConfig(apIP, gateway, subnet);

  WiFi.softAP("Laundry-Nodemcu");

  autoReconnectEnabled = false;

  Serial.println();
  Serial.println("====================================");
  Serial.println("SETUP AP MODE ENABLED");
  Serial.println("SSID: Laundry-Nodemcu");
  Serial.println("IP: 192.168.8.254");
  Serial.println("====================================");
}


// =====================================================
// START RECOVERY AP
// =====================================================

void startRecoveryAP() {

  WiFi.mode(WIFI_AP_STA);

  IPAddress apIP(192, 168, 8, 254);
  IPAddress gateway(192, 168, 8, 254);
  IPAddress subnet(255, 255, 255, 0);

  WiFi.softAPConfig(apIP, gateway, subnet);

  String ssid = config.api_device_id;
  String password = config.api_password;

  if (password.length() < 8) {
    password = "12345678";
  }

  WiFi.softAP(ssid.c_str(), password.c_str());

  Serial.println();
  Serial.println("====================================");
  Serial.println("RECOVERY AP ENABLED");
  Serial.println("SSID: " + ssid);
  Serial.println("Password: " + password);
  Serial.println("IP: 192.168.8.254");
  Serial.println("====================================");
  recoveryAPActive = true;
  apIdleTimer = millis();
  autoReconnectEnabled = false;
}

// =====================================================
// CONNECT WIFI
// =====================================================

void connectToWiFi() {

  if (config.wifi_ssid == "") {
    return;
  }

  debugLog("Connecting to WiFi...");

  WiFi.mode(WIFI_AP_STA);

  IPAddress localIP;
  IPAddress gateway;
  IPAddress subnet;
  IPAddress dns;

  localIP.fromString(config.static_ip);
  gateway.fromString(config.gateway);
  subnet.fromString(config.subnet);
  dns.fromString(config.dns);

  WiFi.config(localIP, gateway, subnet, dns);

  WiFi.begin(config.wifi_ssid.c_str(), config.wifi_password.c_str());

  unsigned long startAttempt = millis();

  while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < recoveryAPDelay) {
    delay(500);
    checkFactoryReset();
    yield();
  }

  if (WiFi.status() == WL_CONNECTED) {

    wifiConnected = true;
    wifiFailSince = 0;
    recoveryAPActive = false;
    autoReconnectEnabled = true;

    debugLog("");
    debugLog("WiFi Connected");
    debugLog("IP Address: " + WiFi.localIP().toString());

    WiFi.softAPdisconnect(true);

    debugLog("AP Disabled");

  } else {

    wifiConnected = false;

    debugLog("");
    debugLog("WiFi Connection Failed");
    debugLog("Waiting before enabling recovery AP...");
  }
}
