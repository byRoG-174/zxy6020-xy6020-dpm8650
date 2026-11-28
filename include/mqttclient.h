#ifndef MQTTCLIENT_H
#define MQTTCLIENT_H

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include "PowerSupply.h"  // 🌟 ИСПРАВЛЕНО: Подключаем универсальный интерфейс вместо xy6020.h
#include "settings.h"

class MqttClient {
private:
    bool            mConnected;
    bool            mAdminMode;
    WiFiClient&     mWiFiClient;
    PubSubClient    mClient;
    PowerSupply*    mPsuPtr;     // 🌟 ИСПРАВЛЕНО: Храним указатель на абстрактный класс БП вместо ссылки
    Settings*       mConfigPtr;  // Указатель на настройки
    unsigned long   mLastTimeStamp;

    static MqttClient* s_instance;

    void reconnect();
    static void staticCallback(char* topic, byte* payload, unsigned int length);
    void topicCallback(char* topic, byte* payload, unsigned int length);

public:
    // 🌟 ИСПРАВЛЕНО: Конструктор теперь принимает указатель PowerSupply*
    MqttClient(WiFiClient &wifiClient, PowerSupply *psu, Settings *config);
    
    void init(bool admin_mode);
    void task();
};

#endif // MQTTCLIENT_H
