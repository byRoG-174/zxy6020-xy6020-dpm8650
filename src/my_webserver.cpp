#include <Arduino.h>
#include "my_webserver.h"
#include <WebServer.h>
#include <WiFi.h> 
#include "result.h"
#include "settings.h"

extern WiFiServer smuServer;
extern WiFiClient smuClient;

MyWebServer::MyWebServer() 
    : mHttpServer(80), mXy(nullptr), mConfig(nullptr) {}

MyWebServer::MyWebServer(PowerSupply *xy_obj, Settings *config)
    : mHttpServer(80), mXy(xy_obj), mConfig(config) {}

void MyWebServer::init(PowerSupply *xy_obj, Settings *config, bool admin_mode) {
  mXy = xy_obj;
  mConfig = config;

  Serial.print("MAC: ");
  Serial.println(WiFi.macAddress());
  
  if (admin_mode) {
    Serial.print("Admin Mode Active! Access Point IP: ");
    Serial.println(WiFi.softAPIP());
  } else {
    Serial.print("Got IP: ");
    Serial.println(WiFi.localIP());
  }

#ifndef ALLOW_PERMANENT_ADMIN_MODE
  if (admin_mode) {
    mHttpServer.on("/", std::bind(&MyWebServer::handleSettings, this));
  } else {
#endif
    mHttpServer.on("/", std::bind(&MyWebServer::handleRoot, this));
#ifndef ALLOW_PERMANENT_ADMIN_MODE
  }
#endif

  mHttpServer.on("/settings.html", std::bind(&MyWebServer::handleSettings, this));
  mHttpServer.onNotFound(std::bind(&MyWebServer::handleNotFound, this));
  
  mHttpServer.on("/control", HTTP_GET, std::bind(&MyWebServer::handleControlGet, this));
  mHttpServer.on("/set_out", HTTP_ANY, std::bind(&MyWebServer::handleSetOutPost, this));
  mHttpServer.on("/set_target", HTTP_ANY, std::bind(&MyWebServer::handleSetTargetPost, this));
  
  mHttpServer.on("/config", HTTP_GET, std::bind(&MyWebServer::handleSettingsGet, this));
  mHttpServer.on("/config", HTTP_POST, std::bind(&MyWebServer::handleSettingsPost, this));
  
  mHttpServer.begin();
  Serial.println("HTTP server started");
}

void MyWebServer::task() { 
  mHttpServer.handleClient(); 
  handleSmuViewBridge(); 
}
void MyWebServer::handleSmuViewBridge() {
  if (smuServer.hasClient()) {
    if (!smuClient || !smuClient.connected()) {
      if (smuClient) smuClient.stop();
      smuClient = smuServer.available();
      smuClient.setNoDelay(true);
      Serial.println("[BRIDGE] SmuView connected!");
    } else {
      WiFiClient anonymous = smuServer.available();
      anonymous.stop();
    }
  }

  if (smuClient && smuClient.connected()) {
    while (smuClient.available() > 0) {
      String command = smuClient.readStringUntil('\n');
      command.replace("\r", ""); 
      command.trim();

      if (command.length() == 0) continue;

      // =================================================================
      // ВЕТКА А: Нативный ASCII протокол Ming He / Juntek
      // =================================================================
      if (command.charAt(0) == 'A' && command.length() >= 3) {
        String cmdType = command.substring(1, 3);
        if (cmdType == "ru" && mXy) {
          uint32_t volt_raw = (uint32_t)(mXy->actualVoltage() * 100.0f);
          char resp[32]; sprintf(resp, "Aru%05u\n", volt_raw);
          smuClient.print(resp);
        }
        else if (cmdType == "ri" && mXy) {
          uint32_t curr_raw = (uint32_t)(mXy->actualCurrent() * 1000.0f);
          char resp[32]; sprintf(resp, "Ari%04u\n", curr_raw);
          smuClient.print(resp);
        }
        else if (cmdType == "ro" && mXy) {
          smuClient.print(mXy->getOutputState() ? "Aro1\n" : "Aro0\n");
        }
        else if (cmdType == "rc" && mXy) {
          smuClient.print(mXy->isCVMode() ? "Arc1\n" : "Arc0\n");
        }
        continue;
      }

      // =================================================================
      // ВЕТКА Б: Сетевой шлюз под чистый драйвер scpi-pps
      // =================================================================
      String cmdUpper = command;
      cmdUpper.toUpperCase();

      // 1. Обязательный стандартный ответ для чистого scpi-pps
      if (cmdUpper == "*IDN?" || cmdUpper == "IDN?") {
        smuClient.print("DIY,scpi-pps,0001,1.0\n"); 
      }
      else if (cmdUpper == "*OPC?" || cmdUpper == "OPC?") {
        smuClient.print("1\n"); 
      }
      else if (cmdUpper == "*STB?" || cmdUpper == "STB?") {
        smuClient.print("0\n"); 
      }
      else if (cmdUpper == "*ESR?" || cmdUpper == "ESR?") {
        smuClient.print("0\n"); 
      }
      else if (cmdUpper == "*CLS" || cmdUpper == "CLS") {
        // Очистка регистров
      }

      // 2. Чтение фактических показаний (Метрология)
      else if (cmdUpper.endsWith("MEASURE:VOLTAGE?") || cmdUpper.endsWith("MEAS:VOLT?") || cmdUpper == "GET:VAL:CH1") {
        if (mXy) smuClient.print(String(mXy->actualVoltage(), 4) + "\n");
      }
      else if (cmdUpper.endsWith("MEASURE:CURRENT?") || cmdUpper.endsWith("MEAS:CURR?") || cmdUpper == "GET:VAL:CH2") {
        if (mXy) smuClient.print(String(mXy->actualCurrent(), 4) + "\n");
      }

      // 3. Чтение установленных значений (Уставок)
      else if (cmdUpper.endsWith("SOURCE:VOLTAGE?") || cmdUpper.endsWith("SOUR:VOLT?")) {
        if (mXy) smuClient.print(String(mXy->targetVoltage(), 4) + "\n");
      }
      else if (cmdUpper.endsWith("SOURCE:CURRENT?") || cmdUpper.endsWith("SOUR:CURR?")) {
        if (mXy) smuClient.print(String(mXy->maxCurrent(), 4) + "\n");
      }

      // 4. Установка значений напряжения и лимита тока
     else if (cmdUpper.startsWith("SET:VOLT ") || cmdUpper.indexOf("VOLTAGE ") != -1 || cmdUpper.indexOf("VOLT ") != -1) {
        if (mXy) {
          float val = command.substring(command.lastIndexOf(' ') + 1).toFloat();
          mXy->setTargetVoltage(val);
          smuClient.print("OK\n"); 
        }
      }
      else if (cmdUpper.startsWith("SET:CURR ") || cmdUpper.indexOf("CURRENT ") != -1 || cmdUpper.indexOf("CURR ") != -1) {
        if (mXy) {
          float val = command.substring(command.lastIndexOf(' ') + 1).toFloat();
          mXy->setMaxCurrent(val);
          smuClient.print("OK\n");
        }
      }

      // 5. Управление состоянием выхода
      else if (cmdUpper == "SET:OUT 1" || cmdUpper.indexOf("OUTPUT 1") != -1 || cmdUpper.indexOf("OUTP ON") != -1 || cmdUpper.indexOf("OUTP 1") != -1) {
        if (mXy) { mXy->setOutput(true); smuClient.print("OK\n"); }
      }
      else if (cmdUpper == "SET:OUT 0" || cmdUpper.indexOf("OUTPUT 0") != -1 || cmdUpper.indexOf("OUTP OFF") != -1 || cmdUpper.indexOf("OUTP 0") != -1) {
        if (mXy) { mXy->setOutput(false); smuClient.print("OK\n"); }
      }
      else if (cmdUpper.endsWith("OUTPUT?") || cmdUpper.endsWith("OUTP?")) {
        if (mXy) smuClient.print(mXy->getOutputState() ? "1\n" : "0\n");
      }
      else if (cmdUpper == "ASA0" || cmdUpper == "COUNTER:RESET") {
        smuClient.print("OK\n");
      }
    } 
  } 
}
void MyWebServer::handleNotFound() {
  mHttpServer.send(404, "text/plain", "Not found");
}

void MyWebServer::handleRoot() { 
  mHttpServer.send_P(200, "text/html", html_index, sizeof(html_index) - 1); 
}

void MyWebServer::handleSettings() { 
  mHttpServer.send_P(200, "text/html", html_settings, sizeof(html_settings) - 1); 
}

void MyWebServer::handleControlGet() {
  if (!mXy || !mConfig) {
    mHttpServer.send(500, "application/json", "{\"error\":\"Not initialized\"}");
    return;
  }

  float act_v = mXy->actualVoltage(); 
  float act_i = mXy->actualCurrent(); 
  float act_p = mXy->actualPower(); 
  bool output_state = mXy->getOutputState(); 

  String psu_model = "Unknown";
  String psu_proto = "UART";
  String psu_mode = mXy->isCVMode() ? "CV" : "CC"; 

  const SettingsData& cfg = mConfig->getConstData();
  uint8_t psu_type = cfg.psu_type;
  if (psu_type == 0) { psu_model = "XY6020"; psu_proto = "Modbus RTU"; } 
  else if (psu_type == 1) { psu_model = "ZXY6020"; psu_proto = "Ming He ASCII"; } 
  else if (psu_type == 2) { psu_model = "DPM8650"; psu_proto = "Juntek ASCII"; }

  String bridge_status = smuClient.connected() ? "SMUview Active" : "SMUview Ready";

  String json = "{";
  json += "\"act_v\":" + String(act_v, 2) + ",";
  json += "\"act_i\":" + String(act_i, 3) + ","; 
  json += "\"act_p\":" + String(act_p, 2) + ",";
  json += "\"in_v\":0.00,";
  json += "\"tar_v\":" + String(mXy->targetVoltage(), 2) + ",";
  json += "\"tar_i\":" + String(mXy->maxCurrent(), 3) + ","; 
  json += "\"tar_p\":" + String(mXy->targetVoltage() * mXy->maxCurrent(), 2) + ",";
  json += "\"out_status\":" + String(output_state ? 1 : 0) + ",";
  json += "\"psu_model\":\"" + psu_model + "\",";
  json += "\"psu_proto\":\"" + psu_proto + "\",";
  json += "\"psu_mode\":\"" + psu_mode + "\",";
  json += "\"bridge\":\"" + bridge_status + "\",";
  json += "\"m1_v\":" + String(cfg.m1_v, 1) + ",\"m1_i\":" + String(cfg.m1_i, 2) + ",";
  json += "\"m2_v\":" + String(cfg.m2_v, 1) + ",\"m2_i\":" + String(cfg.m2_i, 2) + ",";
  json += "\"m3_v\":" + String(cfg.m3_v, 1) + ",\"m3_i\":" + String(cfg.m3_i, 2);
  json += "}";

  mHttpServer.sendHeader("Access-Control-Allow-Origin", "*");
  mHttpServer.send(200, "application/json", json);
}

void MyWebServer::handleSetOutPost() {
  if (!mXy) { mHttpServer.send(500, "application/json", "{\"status\":\"error\"}"); return; }
  mHttpServer.sendHeader("Access-Control-Allow-Origin", "*");
  if (mHttpServer.hasArg("status")) {
    int state = mHttpServer.arg("status").toInt();
    mXy->setOutput(state == 1);
    mHttpServer.send(200, "application/json", "{\"status\":\"success\"}");
  } else {
    mHttpServer.send(400, "application/json", "{\"status\":\"error\",\"msg\":\"Missing status\"}");
  }
}

void MyWebServer::handleSetTargetPost() {
  if (!mXy || !mConfig) { mHttpServer.send(500, "application/json", "{\"status\":\"error\"}"); return; }
  bool success = false;
  String type = mHttpServer.arg("type");
  float val = mHttpServer.arg("val").toFloat();

  if (type == "voltage") { success = mXy->setTargetVoltage(val); } 
  else if (type == "current") { success = mXy->setMaxCurrent(val); } 
  else if (type == "power") { success = true; } 
  else if (type == "preset") {
    int preset_idx = (int)val;
    const SettingsData& cfg = mConfig->getConstData();
    if (preset_idx == 1) { success = mXy->setTargetVoltage(cfg.m1_v) && mXy->setMaxCurrent(cfg.m1_i); } 
    else if (preset_idx == 2) { success = mXy->setTargetVoltage(cfg.m2_v) && mXy->setMaxCurrent(cfg.m2_i); } 
    else if (preset_idx == 3) { success = mXy->setTargetVoltage(cfg.m3_v) && mXy->setMaxCurrent(cfg.m3_i); }
  }
  else if (type == "save_m1") { mConfig->getData().m1_v = val; mConfig->getData().m1_i = mHttpServer.arg("val_i").toFloat(); mConfig->save(); success = true; }
  else if (type == "save_m2") { mConfig->getData().m2_v = val; mConfig->getData().m2_i = mHttpServer.arg("val_i").toFloat(); mConfig->save(); success = true; }
  else if (type == "save_m3") { mConfig->getData().m3_v = val; mConfig->getData().m3_i = mHttpServer.arg("val_i").toFloat(); mConfig->save(); success = true; }

  mHttpServer.sendHeader("Access-Control-Allow-Origin", "*");
  if (success) { mHttpServer.send(200, "application/json", "{\"status\":\"success\"}"); } 
  else { mHttpServer.send(400, "application/json", "{\"status\":\"error\"}"); }
}

void MyWebServer::handleSettingsGet() {
  if (!mConfig) { mHttpServer.send(500, "text/plain", "Internal Error"); return; }
  const SettingsData& cfg = mConfig->getConstData();
  String str = "{";
  str += "\"wifi_ssid\":\"" + String(cfg.wifi_ssid) + "\",";
  str += "\"wifi_password\":\"" + String(cfg.wifi_password) + "\",";
  str += "\"mqtt_broker\":\"" + String(cfg.mqtt_broker) + "\",";
  str += "\"mqtt_port\":" + String(cfg.mqtt_port) + ",";
  str += "\"psu_type\":" + String(cfg.psu_type) + ",";
  str += "\"use_mqtt\":" + String(cfg.use_mqtt ? 1 : 0);
  str += "}";
  mHttpServer.sendHeader("Access-Control-Allow-Origin", "*");
  mHttpServer.send(200, "application/json", str);
}

void MyWebServer::handleSettingsPost() {
  if (!mConfig) { mHttpServer.send(500, "application/json", "{\"status\":\"error\"}"); return; }
  String ssid = mHttpServer.arg("wifi_ssid");
  String password = mHttpServer.arg("wifi_password"); 
  String mqtt_broker = mHttpServer.arg("mqtt_broker");
  String mqtt_port = mHttpServer.arg("mqtt_port");
  String psu_type = mHttpServer.arg("psu_type"); 
  String use_mqtt = mHttpServer.arg("use_mqtt"); 

  bool changed = false;
  if (ssid.length() > 0) {
    mConfig->setWifi(ssid.c_str(), password.length() > 0 ? password.c_str() : mConfig->getConstData().wifi_password);
    changed = true;
  }
  if (mqtt_broker.length() > 0 || mqtt_port.length() > 0) {
    mConfig->setMqtt(mqtt_broker.c_str(), mqtt_port.toInt() > 0 ? mqtt_port.toInt() : 1883);
    changed = true;
  }
  if (psu_type.length() > 0) {
    mConfig->getData().psu_type = (uint8_t)psu_type.toInt();
    mConfig->getData().use_mqtt = (use_mqtt == "1" || use_mqtt == "true");
    changed = true;
  }

  mHttpServer.sendHeader("Access-Control-Allow-Origin", "*");
  if (changed) {
    mConfig->save(); 
    mHttpServer.send(200, "application/json", "{\"status\":\"success\"}");
    delay(2000); 
    ESP.restart();
  }
}
