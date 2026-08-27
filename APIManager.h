#include <ESP8266HTTPClient.h>
#include <WiFiClient.h>
#include "globals.h"

// ==========================
// SEND HTTP POST REQUEST
// ==========================
void sendStatusToAPI(String statusValue) {
  if (!isApiConfigured()) {
    debugLog("API send skipped: configuration not saved");
    pendingApiRetry = false;
    return;
  }

  if (WiFi.status() != WL_CONNECTED) {
    debugLog("API send skipped: WiFi not connected");
    pendingApiRetry = false;
    return;
  }

  WiFiClient client;
  HTTPClient http;

  http.begin(client, config.api_hostname + "/api/machine/");
  http.addHeader("Content-Type", "application/json");
  String jsonPayload = "{";
  

  if (statusValue == "") {
      statusValue = config.current_status;
      config.device_event = "restarted";
      if(config.washing_work_name != ""){
        //restarted but there was a pending laundry work, it means the nodemcu restarted due to power outage or hard reset
        config.device_event = "power_recovered";
      }
  } else if (statusValue == "ready" && config.device_event == "power_recovered") {
      // Outage after washing: keep power_recovered so Odoo can close the order; status stays ready
  } else {
      if (config.device_event != "normal") {
        config.device_event = "normal";
      }
  }

  // JSON Payload
  jsonPayload += "\"api_device_id\":\"" + config.api_device_id + "\",";
  jsonPayload += "\"api_username\":\"" + config.api_username + "\",";
  jsonPayload += "\"api_password\":\"" + config.api_password + "\",";
  jsonPayload += "\"status\":\"" + statusValue + "\",";
  jsonPayload += "\"device_event\":\"" + config.device_event + "\",";
  jsonPayload += "\"washing_work_name\":\"" + config.washing_work_name + "\"";
  
  jsonPayload += "}";

  

  Serial.println();
  Serial.println("POST JSON:");
  Serial.println(jsonPayload);
  Serial.println(config.api_hostname);
  

  // Send POST request
  int httpResponseCode = http.POST(jsonPayload);

  Serial.println();
  Serial.print("HTTP Response Code: ");
  Serial.println(httpResponseCode);

  // Only HTTP 200 counts as success; any other code is treated as connection/API error
  if (httpResponseCode == 200) {

    String response = http.getString();

    Serial.println("API Response:");
    Serial.println(response);
    
    config.current_status = statusValue;

    if(statusValue == "ready") {
      config.washing_work_name = "";
    }
    pendingApiRetry = false;

  } else {
    if (httpResponseCode > 0) {
      Serial.print("HTTP Request Failed (non-200): ");
      Serial.println(http.getString());
    } else {
      Serial.print("HTTP Request Failed: ");
      Serial.println(http.errorToString(httpResponseCode));
    }
    pendingApiRetry = true;
    pendingStatusValue = statusValue;
    nextApiRetryTime = millis() + 5000;
  }

  http.end();

  Serial.println("----------------------------------");
}