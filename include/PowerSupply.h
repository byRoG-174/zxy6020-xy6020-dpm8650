#ifndef POWER_SUPPLY_H
#define POWER_SUPPLY_H

#include <Arduino.h>

class PowerSupply {
public:
    virtual ~PowerSupply() {}
    
    // Обязательные методы управления
    virtual void task() = 0;
    virtual bool setTargetVoltage(float voltage) = 0;
    virtual bool setMaxCurrent(float current) = 0;
    virtual bool setOutput(bool state) = 0;
    
    // Обязательные геттеры данных (фактические измерения)
    virtual float actualVoltage() const = 0;
    virtual float actualCurrent() const = 0;
    virtual float actualPower() const = 0;
    virtual bool isConnected() const = 0;
    virtual bool isCVMode() const = 0;
    
    // Геттер состояния выхода БП для кнопок и веб-сервера
    virtual bool getOutputState() const = 0;

    // Метод для работы SMUview моста в main.cpp
    virtual Stream* getStream() const = 0;

    // 🔥 Геттеры установленных пользователем значений (уставок для синхронизации ползунков SMUview)
    virtual float targetVoltage() const = 0;
    virtual float maxCurrent() const = 0;
};

#endif // POWER_SUPPLY_H
