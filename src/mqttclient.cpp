#include <Arduino.h>
#include "mqttclient.h"
#include <ArduinoJson.h>
#include "settings.h"
#include "PowerSupply.h"

#define MQTT_MAX_RECEIVE_BUFFER_SIZE 768

MqttClient* MqttClient::s_instance = nullptr;

MqttClient::MqttClient(WiFiClient &wifiClient, PowerSupply *psu, Settings *config)
    : mConnected(false),
      mAdminMode(false),
      mWiFiClient(wifiClient),
      mClient(mWiFiClient),
      mPsuPtr(psu),                 
      mConfigPtr(config),              
      mLastTimeStamp(0) {
  s_instance = this;
}

void MqttClient::init(bool admin_mode) {
  mAdminMode = admin_mode;

  if (mAdminMode) {
    mConnected = false;
    Serial.println("[MQTT] Admin mode active — MQTT disabled.");
    return;
  }

  const SettingsData& cfg = mConfigPtr->getConstData();
  if (!cfg.use_mqtt) {
    mConnected = false;
    Serial.println("[MQTT] MQTT is disabled in config.");
    return;
  }

  Serial.println("[MQTT] Initializing client...");
  mClient.setServer(cfg.mqtt_broker, cfg.mqtt_port);
  mClient.setBufferSize(MQTT_MAX_RECEIVE_BUFFER_SIZE);
  mClient.setCallback(MqttClient::staticCallback);

  // Ограничиваем таймаут сокета 1 секундой во избежание зависаний
  mWiFiClient.setTimeout(1); 

  mLastTimeStamp = millis() - 15000; 
}

void MqttClient::task() {
  if (mAdminMode) return;
  if (!mConfigPtr) return;

  // 🔥 РАБОТА ПО ТРЕБОВАНИЮ: Если в конфигурации MQTT выключен
  if (!mConfigPtr->getConstData().use_mqtt) {
    // Если клиент всё еще подключен — принудительно гасим сессию, освобождая ресурсы
    if (mClient.connected()) {
      mClient.disconnect();
      mConnected = false;
      Serial.println("[MQTT] Dynamic Shutdown: MQTT disabled by demand.");
    }
    return; 
  }

  // Если MQTT включен по требованию — обслуживаем соединение
  if (!mClient.connected()) {
    mConnected = false;
    unsigned long now = millis();
    
    if (now - mLastTimeStamp > 15000) {
      mLastTimeStamp = now;
      Serial.println("[MQTT] Attempting reconnect (Non-blocking)...");
      reconnect(); 
    }
  } else {
    mConnected = true;
    mClient.loop(); 
  }
}

void MqttClient::reconnect() {
  if (!mConfigPtr) return;

  const SettingsData& cfg = mConfigPtr->getConstData();
  const char* user = cfg.mqtt_user[0] ? cfg.mqtt_user : nullptr;
  const char* pass = cfg.mqtt_password[0] ? cfg.mqtt_password : nullptr;

  if (!mClient.connect(cfg.mqtt_id, user, pass, nullptr, 0, false, nullptr, false)) {
    Serial.print("[MQTT] Connect failed, rc=");
    Serial.println(mClient.state());
    yield();
  } else {
    mConnected = true;
    Serial.println("[MQTT] Connected successfully!");

    if (mClient.subscribe(cfg.smi_topic)) {
      Serial.printf("[MQTT] Subscribed to topic: %s\n", cfg.smi_topic);
    } else {
      Serial.println("[MQTT] Failed to subscribe");
    }
  }
}

void MqttClient::staticCallback(char *topic, byte *payload, unsigned int length) {
  if (s_instance) {
    s_instance->topicCallback(topic, payload, length);
  }
}

void MqttClient::topicCallback(char *topic, byte *payload, unsigned int length) {
  if (!mConfigPtr || !mPsuPtr) return;

  const SettingsData& cfg = mConfigPtr->getConstData();

  if (cfg.zero_feed_in && strcmp(topic, cfg.smi_topic) == 0) {
    const char* sensor_name = cfg.sm_name;

    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, payload, length);

    if (error) {
      Serial.printf("JSON parse error: %s\n", error.c_str());
      return;
    }

    if (doc[sensor_name]) {
      JsonObject sensor = doc[sensor_name].as<JsonObject>();

      if (sensor["Power"]) {
        float power_value = sensor["Power"].as<float>();
        power_value += mPsuPtr->actualPower();

        if (power_value > 0) {
          if (power_value > cfg.max_power) {
            power_value = cfg.max_power;
          }
          Serial.printf("Adjusted power value to %0.1f\n", power_value);
        }
      }
    }
  }
}
