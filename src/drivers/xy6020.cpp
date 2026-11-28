#include "xy6020.h"

Xy6020::Xy6020(Settings* config, int8_t rx_pin, int8_t tx_pin, uint8_t slave_address)
    : mConfigPtr(config)
    , mSlaveAddr(slave_address)
    , mRxPin(rx_pin)
    , mTxPin(tx_pin)
    , mPortPtr(nullptr)
    , mConnectionStatus(false)
    , mReadResultCounter(0)
    , mTargetVoltageVal(0.0f)
    , mMaxCurrentVal(0.0f)
    , mCurrentExpectedReg(0)
{
    mTs = millis();
    memset(mRegisters, 0, sizeof(mRegisters));

    HardwareSerial *tempSerial = new HardwareSerial(1); 
    tempSerial->begin(9600, SERIAL_8N1, rx_pin, tx_pin);
    mPortPtr = tempSerial; 

    mModBus.begin(mSlaveAddr, *mPortPtr);
    mConnectionStatus = false;
}

Xy6020::~Xy6020() {
    if (mPortPtr) {
        delete mPortPtr;
    }
}

void Xy6020::task() {
    mModBus.task(); 

    if (millis() - mTs > 400) {
        mTs = millis();
        static uint8_t queryStep = 0;
        
        if (queryStep == 0) {
            mCurrentExpectedReg = ActualVoltage;
            mModBus.readHreg(ActualVoltage, 1, staticReadHregCb, this);
        } else if (queryStep == 1) {
            mCurrentExpectedReg = ActualCurrent;
            mModBus.readHreg(ActualCurrent, 1, staticReadHregCb, this);
        } else if (queryStep == 2) {
            mCurrentExpectedReg = ActualPower;
            mModBus.readHreg(ActualPower, 1, staticReadHregCb, this);
        }
        queryStep = (queryStep + 1) % 3;
    }
}
bool Xy6020::staticReadHregCb(ModbusMaster::ResultCode event, uint16_t transactionId, void *context) {
    Xy6020* self = (Xy6020*)context;
    return self->readHregCb(event, transactionId, context); 
}

bool Xy6020::readHregCb(ModbusMaster::ResultCode event, uint16_t transactionId, void *context) {
    if (event == ModbusMaster::kSuccess) {
        mConnectionStatus = true;
        uint16_t regValue = mModBus.getResponseBuffer(0); 
        if (mModBus.getCommand() == 0x03) { 
             if (mCurrentExpectedReg < Xy6020RegistersMax) {
                 mRegisters[mCurrentExpectedReg] = regValue;
             }
        }
        return true;
    } else {
        mConnectionStatus = false;
        return false;
    }
}

bool Xy6020::staticWriteCb(ModbusMaster::ResultCode event, uint16_t transactionId, void *context) {
    Xy6020* self = (Xy6020*)context;
    return self->writeCb(event, transactionId, context);
}

bool Xy6020::writeCb(ModbusMaster::ResultCode event, uint16_t transactionId, void *context) {
    return (event == ModbusMaster::kSuccess);
}

bool Xy6020::setTargetVoltage(float voltage) {
    uint16_t val = (uint16_t)(voltage * 100.0f); 
    return mModBus.writeHreg(TargetVoltage, val, staticWriteCb, this);
}

bool Xy6020::setMaxCurrent(float current) {
    uint16_t val = (uint16_t)(current * 1000.0f);
    return mModBus.writeHreg(MaxCurrent, val, staticWriteCb, this);
}

bool Xy6020::setOutput(bool state) {
    uint16_t outputRegisterAddress = 18; 
    return mModBus.writeHreg(outputRegisterAddress, state ? 1 : 0, staticWriteCb, this);
}

bool Xy6020::getOutputState() const {
    if (18 < Xy6020RegistersMax) {
        return (mRegisters[18] == 1);
    }
    return false; 
}

void Xy6020::setRegister(Register reg, uint16_t value) {
    if (reg < Xy6020RegistersMax) {
        mRegisters[reg] = value;
    }
}
