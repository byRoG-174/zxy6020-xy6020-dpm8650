#ifndef SETTINGS_H
#define SETTINGS_H

#include <Arduino.h>
#include <Preferences.h>

struct SettingsData {
    char wifi_ssid[32];
    char wifi_password[64];
    char mqtt_broker[64];
    uint16_t mqtt_port;
    char mqtt_id[64];
    char mqtt_user[64];
    char mqtt_password[64];
    char smi_topic[64];
    char sm_name[32];
    
    uint32_t static_ip;
    uint32_t gateway;
    uint32_t subnet;
    
    float max_power;
    bool enable_input_limits;
    float switch_off_voltage;
    float switch_on_voltage;
    bool zero_feed_in;
    
    uint8_t psu_type; 
    bool use_mqtt;

    float m1_v; float m1_i;
    float m2_v; float m2_i;
    float m3_v; float m3_i;
};

class Settings {
private:
    Preferences prefs;
    SettingsData _data;
    bool _initialized = false;

public:
    Settings() : _initialized(false) {}

    ~Settings() {
        if (_initialized) {
            prefs.end();
        }
    }

    bool init() {
        bool ok = prefs.begin("xy6020", false);
        if (!ok) {
            Serial.println("[Settings] Failed to open NVS. Going to Admin Mode.");
            return false;
        }
        _initialized = true;
        load();
        return true;
    }

    void load() {
        if (!_initialized) return;

        strncpy(_data.wifi_ssid, prefs.getString("wifi_ssid", "MY-SSID").c_str(), sizeof(_data.wifi_ssid) - 1);
        _data.wifi_ssid[sizeof(_data.wifi_ssid) - 1] = '\0';

        strncpy(_data.wifi_password, prefs.getString("w_pass", "").c_str(), sizeof(_data.wifi_password) - 1);
        _data.wifi_password[sizeof(_data.wifi_password) - 1] = '\0';

        strncpy(_data.mqtt_broker, prefs.getString("mqtt_broker", "0.0.0.0").c_str(), sizeof(_data.mqtt_broker) - 1);
        _data.mqtt_broker[sizeof(_data.mqtt_broker) - 1] = '\0';

        _data.mqtt_port = prefs.getInt("mqtt_port", 1883);

        strncpy(_data.mqtt_id, prefs.getString("mqtt_id", "esp32-xy6020").c_str(), sizeof(_data.mqtt_id) - 1);
        _data.mqtt_id[sizeof(_data.mqtt_id) - 1] = '\0';

        strncpy(_data.mqtt_user, prefs.getString("mqtt_user", "").c_str(), sizeof(_data.mqtt_user) - 1);
        _data.mqtt_user[sizeof(_data.mqtt_user) - 1] = '\0';

        strncpy(_data.mqtt_password, prefs.getString("mq_pass", "").c_str(), sizeof(_data.mqtt_password) - 1);
        _data.mqtt_password[sizeof(_data.mqtt_password) - 1] = '\0';

        strncpy(_data.smi_topic, prefs.getString("smi_topic", "xy6020/status").c_str(), sizeof(_data.smi_topic) - 1);
        _data.smi_topic[sizeof(_data.smi_topic) - 1] = '\0';

        strncpy(_data.sm_name, prefs.getString("sm_name", "XY6020").c_str(), sizeof(_data.sm_name) - 1);
        _data.sm_name[sizeof(_data.sm_name) - 1] = '\0';

        _data.static_ip = prefs.getUInt("static_ip", 0);
        _data.gateway = prefs.getUInt("gateway", 0);
        _data.subnet = prefs.getUInt("subnet", 0xFFFFFF00);

        _data.max_power = prefs.getFloat("max_power", 10.0f);
        _data.enable_input_limits = prefs.getBool("en_in_limits", true);
        _data.switch_off_voltage = prefs.getFloat("sw_off_volt", 11.0f);
        _data.switch_on_voltage = prefs.getFloat("sw_on_volt", 12.0f);
        _data.zero_feed_in = prefs.getBool("zero_feed_in", false);
        _data.psu_type = prefs.getUChar("psu_type", 0); 

        _data.use_mqtt = prefs.getBool("use_mqtt", false);
        _data.m1_v = prefs.getFloat("m1_v", 5.0f);   _data.m1_i = prefs.getFloat("m1_i", 2.5f);
        _data.m2_v = prefs.getFloat("m2_v", 12.0f);  _data.m2_i = prefs.getFloat("m2_i", 2.5f);
        _data.m3_v = prefs.getFloat("m3_v", 19.0f);  _data.m3_i = prefs.getFloat("m3_i", 3.5f);
    }
    void save() {
        if (!_initialized) return;
        prefs.putString("wifi_ssid", _data.wifi_ssid);
        prefs.putString("w_pass", _data.wifi_password);      
        prefs.putString("mqtt_broker", _data.mqtt_broker);
        prefs.putInt("mqtt_port", _data.mqtt_port);
        prefs.putString("mqtt_id", _data.mqtt_id);
        prefs.putString("mqtt_user", _data.mqtt_user);
        prefs.putString("mq_pass", _data.mqtt_password);     
        prefs.putString("smi_topic", _data.smi_topic);
        prefs.putString("sm_name", _data.sm_name);
        
        prefs.putUInt("static_ip", _data.static_ip);
        prefs.putUInt("gateway", _data.gateway);
        prefs.putUInt("subnet", _data.subnet);
        
        prefs.putFloat("max_power", _data.max_power);
        prefs.putBool("en_in_limits", _data.enable_input_limits);
        prefs.putFloat("sw_off_volt", _data.switch_off_voltage);
        prefs.putFloat("sw_on_volt", _data.switch_on_voltage);
        
        prefs.putBool("zero_feed_in", _data.zero_feed_in);
        prefs.putUChar("psu_type", _data.psu_type); 

        prefs.putBool("use_mqtt", _data.use_mqtt);
        prefs.putFloat("m1_v", _data.m1_v); prefs.putFloat("m1_i", _data.m1_i);
        prefs.putFloat("m2_v", _data.m2_v); prefs.putFloat("m2_i", _data.m2_i);
        prefs.putFloat("m3_v", _data.m3_v); prefs.putFloat("m3_i", _data.m3_i);

        // Исправлено: принудительный сброс кэша NVS во Flash-память чипа
        prefs.end();
        prefs.begin("xy6020", false); 
    }

    SettingsData& getData() { return _data; }
    const SettingsData& getConstData() const { return _data; }

    String ipToString(uint32_t ip) const {
        IPAddress addr(ip);
        return addr.toString();
    }

    void setWifi(const char* ssid, const char* password) {
        if (ssid) {
            strncpy(_data.wifi_ssid, ssid, sizeof(_data.wifi_ssid) - 1);
            _data.wifi_ssid[sizeof(_data.wifi_ssid) - 1] = '\0';
        }
        if (password) {
            strncpy(_data.wifi_password, password, sizeof(_data.wifi_password) - 1);
            _data.wifi_password[sizeof(_data.wifi_password) - 1] = '\0';
        }
        save();
    }

    void setMqtt(const char* broker, uint16_t port) {
        if (broker) {
            strncpy(_data.mqtt_broker, broker, sizeof(_data.mqtt_broker) - 1);
            _data.mqtt_broker[sizeof(_data.mqtt_broker) - 1] = '\0';
        }
        _data.mqtt_port = port;
        save();
    }
};

#endif // SETTINGS_H
