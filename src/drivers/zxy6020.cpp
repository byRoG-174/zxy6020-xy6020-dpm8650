#include "zxy6020.h"

// Конструктор: инициализируем все внутренние поля класса
Zxy6020::Zxy6020(int8_t rx_pin, int8_t tx_pin, uint32_t baudrate)
    : mPortPtr(nullptr)
    , mTs(0)
    , mQueryState(0)
    , mActV(0.0f)
    , mActI(0.0f)
    , mActP(0.0f)
    , mTarV(0.0f)
    , mTarI(0.0f)
    , mConnected(false)
    , mOutputState(false)
    , mIsCV(true)
    , mRxBuffer("")
{
    HardwareSerial *tempSerial = new HardwareSerial(1); 
    tempSerial->begin(baudrate, SERIAL_8N1, rx_pin, tx_pin);
    mPortPtr = tempSerial;
    mTs = millis();
}

void Zxy6020::task() {
    if (!mPortPtr) return;

    // 1. Сбор данных из UART до символа \n (0x0A)
    while (mPortPtr->available() > 0) {
        char c = (char)mPortPtr->read();
        if (c == '\r') continue;
        
        if (c == 'A') { 
            mRxBuffer = "A"; // Начало ответа прибора с адресом A
        } else if (mRxBuffer.length() > 0) {
            mRxBuffer += c;
            
            if (c == '\n') {
                mRxBuffer.trim();
                parseResponse(mRxBuffer);
                mRxBuffer = "";
            }
        }
    }

    // 2. Последовательный опрос параметров
    if (millis() - mTs > 300) {
        mTs = millis();
        switch (mQueryState) {
            case 0: mPortPtr->print("Aru\n"); break; // Запрос фактического U
            case 1: mPortPtr->print("Ari\n"); break; // Запрос фактического I
            case 2: mPortPtr->print("Aro\n"); break; // Запрос состояния выхода
            case 3: mPortPtr->print("Arc\n"); break; // Запрос режима CC/CV
        }
        mQueryState = (mQueryState + 1) % 4;
    }
}

// Парсинг официального ASCII-протокола
void Zxy6020::parseResponse(const String& res) {
    if (res.length() < 4) return;
    mConnected = true;

    if (res.startsWith("Aru") && res.length() == 8) {
        float val = res.substring(3).toFloat();
        mActV = val / 100.0f;
        mActP = mActV * mActI;
    }
    else if (res.startsWith("Ari") && res.length() == 7) {
        float val = res.substring(3).toFloat();
        mActI = val / 1000.0f;
        mActP = mActV * mActI;
    }
    else if (res.startsWith("Aro") && res.length() == 4) {
        mOutputState = (res.charAt(3) == '1');
    }
    else if (res.startsWith("Arc") && res.length() == 4) {
        mIsCV = (res.charAt(3) == '1');
    }
}

bool Zxy6020::setTargetVoltage(float voltage) {
    if (!mPortPtr) return false;
    
    mTarV = voltage; // Локальное сохранение уставки
    
    uint16_t val = (uint16_t)(voltage * 100.0f);
    char cmd[16]; // ИСПРАВЛЕНО: Выделен фиксированный буфер на 16 байт вместо сырого char
    sprintf(cmd, "Asu%05u\n", val);
    mPortPtr->print(cmd);
    return true;
}

bool Zxy6020::setMaxCurrent(float current) {
    if (!mPortPtr) return false;
    
    mTarI = current; // Локальное сохранение уставки
    
    uint16_t val = (uint16_t)(current * 1000.0f);
    char cmd[16]; // ИСПРАВЛЕНО: Выделен фиксированный буфер на 16 байт вместо сырого char
    sprintf(cmd, "Asi%04u\n", val);
    mPortPtr->print(cmd);
    return true;
}

bool Zxy6020::setOutput(bool state) {
    if (!mPortPtr) return false;
    mPortPtr->printf("Aso%c\n", state ? '1' : '0');
    return true;
}
