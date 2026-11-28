#include <Arduino.h>
#include <WiFi.h>
#include <ESP_MultiResetDetector.h>
#include "esp_wifi.h"

#include "settings.h"       
#include "PowerSupply.h"  
#include "xy6020.h"       
#include "zxy6020.h"      
#include "dpm8650.h"      
#include "my_webserver.h"
#include "mqttclient.h"

#define ACCESS_POINT_NAME "PSU_Config_AP"

#undef MRD_TIMEOUT
#define MRD_TIMEOUT 5
#undef MRD_ADDRESS
#define MRD_ADDRESS 1024

#define XY_RX_PIN 6
#define XY_TX_PIN 7

#ifdef USE_BUTTON_CTRL
#include "buttonctrl.h" 
ButtonCtrl* pButtons = nullptr;
#endif

WiFiClient espClient;
unsigned long ts;

Settings settings;
MultiResetDetector mrd(MRD_TIMEOUT, MRD_ADDRESS);

PowerSupply*  pPsu  = nullptr; 
MyWebServer*  pWeb  = nullptr;
MqttClient*   pMqtt = nullptr;

WiFiServer smuServer(8888);
WiFiClient smuClient;

void setup() {
  Serial.begin(115200);
  delay(200); 
  Serial.println("--- Starting Universal Dynamic PSU System ---");

  if (!settings.init()) {
    Serial.println("[ERROR] NVS init failed. Forcing Admin Mode.");
    WiFi.mode(WIFI_AP);
    WiFi.softAP(ACCESS_POINT_NAME, nullptr);
    pWeb = new MyWebServer();
    pWeb->init(pPsu, &settings, true);
    return; 
  }

  const SettingsData& cfg = settings.getConstData(); 
  bool admin_mode = false;

  if (strlen(cfg.wifi_ssid) == 0 || strcmp(cfg.wifi_ssid, "MY-SSID") == 0) {
      Serial.println("\nADMIN MODE ACTIVATED!");
      WiFi.mode(WIFI_AP);
      WiFi.softAP(ACCESS_POINT_NAME, nullptr);
      admin_mode = true;
  } else {
      WiFi.disconnect(true, true);
      delay(200);
      WiFi.mode(WIFI_STA);
      
      wifi_init_config_t init_cfg = WIFI_INIT_CONFIG_DEFAULT();
      esp_wifi_init(&init_cfg);
      
      wifi_country_t country;
      strcpy(country.cc, "CN"); 
      country.schan = 1;
      country.nchan = 13;
      country.policy = WIFI_COUNTRY_POLICY_AUTO; 
      esp_wifi_set_country(&country);

      esp_wifi_set_ps(WIFI_PS_NONE);
      WiFi.setMinSecurity(WIFI_AUTH_WPA2_PSK); 

      WiFi.begin(cfg.wifi_ssid, cfg.wifi_password);
      
      ts = millis();
      const unsigned long connect_timeout = 20000UL; 
      unsigned long next_dot_time = ts + 1000;
      
      while (WiFi.status() != WL_CONNECTED && (millis() - ts) < connect_timeout) {
          mrd.loop();
          if (millis() >= next_dot_time) {
              next_dot_time += 1000;
              Serial.print(".");
          }
          yield();
          delay(100); 
      }
      
      if (WiFi.status() != WL_CONNECTED) {
          Serial.println("\nWiFi connection FAILED. Starting Access Point...");
          WiFi.mode(WIFI_AP);
          WiFi.softAP(ACCESS_POINT_NAME, nullptr);
          admin_mode = true; 
      } else {
          Serial.printf("\nConnected! IP: %s\n", WiFi.localIP().toString().c_str());
      }
  }

  uint8_t psuType = cfg.psu_type;
  switch (psuType) {
    case 0:
      pPsu = new Xy6020(&settings, XY_RX_PIN, XY_TX_PIN, 1);
      Serial.println("[SYSTEM] Active Profile: XY6020 (Modbus RTU)");
      break;
    case 1:
      pPsu = new Zxy6020(XY_RX_PIN, XY_TX_PIN, 9600);
      Serial.println("[SYSTEM] Active Profile: ZXY6020 (Ming He ASCII)");
      break;
    case 2:
      pPsu = new Dpm8650(XY_RX_PIN, XY_TX_PIN, 9600);
      Serial.println("[SYSTEM] Active Profile: JUNTEK DPM8650 (ASCII with comma)");
      break;
    default:
      pPsu = new Xy6020(&settings, XY_RX_PIN, XY_TX_PIN, 1);
      Serial.println("[SYSTEM] Unknown profile. Fallback to XY6020 Modbus.");
      break;
  }

  pWeb = new MyWebServer(pPsu, &settings);
  pMqtt = new MqttClient(espClient, pPsu, &settings); 
  
#ifdef USE_BUTTON_CTRL
  if (pPsu) {
    pButtons = new ButtonCtrl(*pPsu, 1, 2, 3);
    pButtons->init();
  }
#endif
  
  pWeb->init(pPsu, &settings, admin_mode);
  pMqtt->init(admin_mode);

  smuServer.begin();
  Serial.println("System initialized successfully.");
}

void loop() {
  if (!pWeb) {
    delay(1000);
    return;
  }

  // 1. Сеть и SCPI-мост SmuView
  pWeb->task();
  mrd.loop();

  // 2. Постоянный опрос физического БП работает ВСЕГДА
  if (pPsu) {
    pPsu->task();
    pMqtt->task();
  }
  
#ifdef USE_BUTTON_CTRL
  if (pButtons) pButtons->task();
#endif
}
