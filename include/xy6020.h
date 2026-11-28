#ifndef XY6020_H
#define XY6020_H

#include <Arduino.h>
#include "PowerSupply.h"  
#include "settings.h"
#include "modbus/ModbusMaster.h"

enum Register {
  ActualVoltage = 0,
  ActualCurrent = 1,
  ActualPower   = 2,
  TargetVoltage  = 3,
  MaxCurrent     = 4,
  Xy6020RegistersMax = 20
};

class Xy6020 : public PowerSupply { 
private:
    Settings* mConfigPtr;
    uint8_t   mSlaveAddr;
    int8_t    mRxPin;
    int8_t    mTxPin;
    
    Stream*   mPortPtr; 
    ModbusMaster    mModBus; 
    
    bool            mConnectionStatus;
    unsigned long   mTs;
    uint16_t        mReadResultCounter;
    float           mTargetVoltageVal;
    float           mMaxCurrentVal;

    uint16_t mRegisters[Xy6020RegistersMax];
    uint16_t mCurrentExpectedReg;

    static bool staticReadHregCb(ModbusMaster::ResultCode event, uint16_t transactionId, void *context);
    static bool staticWriteCb(ModbusMaster::ResultCode event, uint16_t transactionId, void *context);

    bool readHregCb(ModbusMaster::ResultCode event, uint16_t transactionId, void *data);
    bool writeCb(ModbusMaster::ResultCode event, uint16_t transactionId, void *data);

public:
    Xy6020(Settings* config, int8_t rx_pin, int8_t tx_pin, uint8_t slave_address);
    virtual ~Xy6020() override;

    void task() override;
    bool setTargetVoltage(float voltage) override;
    bool setMaxCurrent(float current) override;
    bool setOutput(bool state) override; 
    void setRegister(Register reg, uint16_t value);
    
    bool isConnected() const override { return mConnectionStatus; }

    float actualVoltage() const override { return (float)mRegisters[ActualVoltage] / 100.0f; }
    float actualCurrent() const override { return (float)mRegisters[ActualCurrent] / 1000.0f; }
    float actualPower() const override   { return (float)mRegisters[ActualPower] / 100.0f; }

    // Возвращаем целевые уставки из памяти Modbus прибора
    float targetVoltage() const override { return (float)mRegisters[TargetVoltage] / 100.0f; }
    float maxCurrent() const override    { return (float)mRegisters[MaxCurrent] / 1000.0f; }

    bool isCVMode() const override       { return true; }
    bool getOutputState() const override; 

    Stream* getStream() const override { return mPortPtr; }
};

#endif
