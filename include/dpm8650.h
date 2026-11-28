#ifndef DPM8650_H
#define DPM8650_H

#include "PowerSupply.h"
#include <Arduino.h>

class Dpm8650 : public PowerSupply {
private:
    Stream*       mPortPtr;          
    unsigned long mTs;               
    float         mActV;             
    float         mActI;             
    float         mActP;             
    
    // Переменные для хранения установленных пользователем значений (уставок)
    float         mTarV;             
    float         mTarI;             
    
    bool          mConnected;        
    bool          mOutputState;      
    String        mRxBuffer;         

    void parseResponse(const String& res); 

public:
    Dpm8650(int8_t rx_pin, int8_t tx_pin, uint32_t baudrate = 9600);
    virtual ~Dpm8650() override {}

    void task() override;
    bool setTargetVoltage(float voltage) override;
    bool setMaxCurrent(float current) override;
    bool setOutput(bool state) override;
    
    float actualVoltage() const override { return mActV; }
    float actualCurrent() const override { return mActI; }
    float actualPower() const override   { return mActP; }
    
    // Считывание реальных локальных уставок, заданных через Web UI или SmuView
    float targetVoltage() const override { return mTarV; }
    float maxCurrent() const override    { return mTarI; }
    
    bool isConnected() const override    { return mConnected; }

    // Временная заглушка CV режима для совместимости интерфейса
    bool isCVMode() const override       { return true; }
    
    // Реализация нового обязательного геттера состояния выхода
    bool getOutputState() const override { return mOutputState; }

    // Добавлен override, чтобы исправить ошибку чисто виртуального интерфейса
    Stream* getStream() const override   { return mPortPtr; }
};

#endif // DPM8650_H
