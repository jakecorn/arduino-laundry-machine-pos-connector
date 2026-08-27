#ifndef CONFIG_FORM_H
#define CONFIG_FORM_H
#include "globals.h"
// =====================================================
// HTML PAGE
// =====================================================

String htmlPage() {

  String html = "<!DOCTYPE html>";
  html += R"rawliteral(
    <script>

    async function loadSensorValue() {

      try {

        const response = await fetch('/sensor');

        const data = await response.json();

        document.getElementById('sensorValue').innerHTML = data.value;

      } catch(e) {

        console.log(e);
      }
    }

    setInterval(loadSensorValue, 1000);

    loadSensorValue();

    </script>
    )rawliteral";

    html += "<html>";
    html += "<head>";
    html += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
    html += "<title>Laundry NodeMCU</title>";

    html += "<style>";
    html += "body{font-family:Arial;padding:20px;background:#f2f2f2;}";
    html += "input,button{width:100%;padding:12px;margin-top:10px;}";
    html += "button{background:#007bff;color:white;border:none;}";
    html += "h2{margin-bottom:5px;}";
    html += "small{color:gray;}";
    html += "</style>";

    html += "</head>";
    html += "<body>";

    html += "<h2>Laundry NodeMCU Config 123</h2>";

    if (wifiConnected) {
      html += "<small>Connected IP: ";
      html += WiFi.localIP().toString();
      html += "</small><br><br>";
    }



    html += "<form method='POST' action='/save'>";
    html += "<input name='wifi_ssid' placeholder='WiFi SSID' value='" + config.wifi_ssid + "'>";
    html += "<input name='wifi_password' placeholder='WiFi Password' value='" + config.wifi_password + "'>";

    html += "<input name='static_ip' placeholder='Static IP' value='" + config.static_ip + "'>";
    html += "<input name='gateway' placeholder='Gateway' value='" + config.gateway + "'>";
    html += "<input name='subnet' placeholder='Subnet' value='" + config.subnet + "'>";
    html += "<input name='dns' placeholder='DNS' value='" + config.dns + "'>";

    html += "<input name='api_hostname' placeholder='API Hostname' value='" + config.api_hostname + "' placeholder='http://192.168.10.123:8081'>";
    html += "<input name='api_username' placeholder='API Username' value='" + config.api_username + "'>";
    html += "<input name='api_password' placeholder='API Password' value='" + config.api_password + "'>";
    html += "<input name='api_device_id' placeholder='API Device ID' value='" + config.api_device_id + "'>";

    html += "<label><br>Sensor Value</label>";
    html += "<input name='sensor_min_value' placeholder='Sensor Minimum Value' value='" + String(config.sensor_min_value) + "'>";
    html += "<input name='sensor_max_value' placeholder='Sensor Maximum Value' value='" + String(config.sensor_max_value) + "'>";

    html += "<label>Debug Enabled</label>";
    html += "<select name='debug_enabled'>";
    html += "<option value='1'" + String(config.debug_enabled ? " selected" : "") + ">YES</option>";
    html += "<option value='0'" + String(!config.debug_enabled ? " selected" : "") + ">NO</option>";
    html += "</select>";

    html += "<div style='background:white;padding:15px;border-radius:8px;margin-bottom:20px;margin-top: 15px;text-align: center'>";
    html += "<h3>Sensor Calibration</h3>";
    html += "<p>Realtime Sensor Value:</p>";
    html += "<h1 id='sensorValue'>0</h1>";
    html += "</div>";

    html += "<button type='submit'>Save Configuration</button>";

    html += "</form>";

    html += "<br>";

    html += "<a href='/reboot'><button>Reboot Device</button></a>";

    html += "</body>";
    html += "</html>";

  return html;
}


#endif