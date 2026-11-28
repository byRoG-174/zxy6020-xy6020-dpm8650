#ifndef ZXY6020_H
#define ZXY6020_H

#include "PowerSupply.h"
#include <Arduino.h>

class Zxy6020 : public PowerSupply {
private:
    Stream*       mPortPtr;          
    unsigned long mTs;               
    uint8_t       mQueryState;       
    float         mActV;             
    float         mActI;             
    float         mActP;             
    float         mTarV;             
    float         mTarI;             
    bool          mConnected;        
    bool          mOutputState;      
    bool          mIsCV;             
    String        mRxBuffer;         

    void parseResponse(const String& res); 

public:
    Zxy6020(int8_t rx_pin, int8_t tx_pin, uint32_t baudrate = 9600);
    virtual ~Zxy6020() override {}
   
    void task() override;
    bool setTargetVoltage(float voltage) override;
    bool setMaxCurrent(float current) override;
    bool setOutput(bool state) override;
    
    float actualVoltage() const override { return mActV; }
    float actualCurrent() const override { return mActI; }
    float actualPower() const override   { return mActP; }
    float targetVoltage() const override { return mTarV; } // Имя вашей переменной уставки V
    float maxCurrent() const override { return mTarI; }    // Имя вашей переменной уставки I
    bool isConnected() const override    { return mConnected; }

    // Возвращаем реальный статус режима стабилизации из парсера
    bool isCVMode() const override       { return mIsCV; }
    
    // 🔥 Реализация нового обязательного геттера состояния выхода
    bool getOutputState() const override { return mOutputState; }

    Stream* getStream() const override { return mPortPtr; }
};

#endif // ZXY6020_H
