#ifndef MY_WEBSERVER_H
#define MY_WEBSERVER_H

#include <Arduino.h>
#include <WebServer.h>
#include "PowerSupply.h"  // Подключаем абстрактный интерфейс
#include "settings.h"

class MyWebServer {
private:
    WebServer mHttpServer;
    PowerSupply* mXy;     // Указатель на базовый абстрактный класс БП
    Settings* mConfig;

    void handleRoot();
    void handleSettings();
    void handleNotFound();
    void handleControlGet();
    void handleSetOutPost();      // Управление выходом (Вкл/Выкл)
    void handleSetTargetPost();   // Управление значениями (V/A)
    void handleSettingsGet();
    void handleSettingsPost();

public:
    MyWebServer();
    MyWebServer(PowerSupply *xy_obj, Settings *config); // Универсальный тип
    
    void init(PowerSupply *xy_obj, Settings *config, bool admin_mode = false); // Универсальный тип
    void task();
    
    // Метод обработки сетевого моста SmuView
    void handleSmuViewBridge();
};

#endif // MY_WEBSERVER_H
