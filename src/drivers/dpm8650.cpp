#include "dpm8650.h"

Dpm8650::Dpm8650(int8_t rx_pin, int8_t tx_pin, uint32_t baudrate)
    : mPortPtr(nullptr)
    , mTs(0)
    , mActV(0.0f)
    , mActI(0.0f)
    , mActP(0.0f)
    , mTarV(0.0f) // Инициализируем уставку напряжения
    , mTarI(0.0f) // Инициализируем уставку тока
    , mConnected(false)
    , mOutputState(false)
    , mRxBuffer("")
{
    HardwareSerial *tempSerial = new HardwareSerial(1); 
    tempSerial->begin(baudrate, SERIAL_8N1, rx_pin, tx_pin);
    mPortPtr = tempSerial;
    mTs = millis();
}

void Dpm8650::task() {
    if (!mPortPtr) return;

    // 1. Сбор данных из UART до символа \n
    while (mPortPtr->available() > 0) {
        char c = (char)mPortPtr->read();
        if (c == '\r') continue;
        
        if (c == ':') { 
            mRxBuffer = ":"; // Начало посылки JUNTEK
        } else if (mRxBuffer.length() > 0) {
            mRxBuffer += c;
            
            if (c == '\n') {
                mRxBuffer.trim(); // Убираем перенос строки
                parseResponse(mRxBuffer);
                mRxBuffer = "";
            }
        }
    }

    // 2. Циклический опрос прибора раз в 1 секунду одной командой :01r00=0\n
    if (millis() - mTs > 1000) {
        mTs = millis();
        mPortPtr->print(":01r00=0\n"); 
    }
}

// Парсер ответа JUNTEK DPM8650 (Полный формат ответа: ":01r00=Volt,Curr,Out,CC_CV,TarV,TarI")
// Пример: ":01r00=1250,0350,1,1,2400,3000" -> 12.5V, 0.35A, Out ON, CV, Target 24.0V, Limit 3.0A
void Dpm8650::parseResponse(const String& res) {
    if (res.startsWith(":01r00=") && res.length() > 10) {
        mConnected = true;
        
        // Отрезаем заголовок ":01r00="
        String dataPart = res.substring(7);
        
        // Разбираем строку по запятым
        int comma1 = dataPart.indexOf(',');
        int comma2 = dataPart.indexOf(',', comma1 + 1);
        int comma3 = dataPart.indexOf(',', comma2 + 1);
        int comma4 = dataPart.indexOf(',', comma3 + 1);
        int comma5 = dataPart.indexOf(',', comma4 + 1);
        
        if (comma1 > 0 && comma2 > 0) {
            // 1. Фактическое напряжение (1250 -> 12.50V)
            float vVal = dataPart.substring(0, comma1).toFloat();
            mActV = vVal / 100.0f;
            
            // 2. Фактический ток (0350 -> 0.350A)
            float iVal = dataPart.substring(comma1 + 1, comma2).toFloat();
            mActI = iVal / 1000.0f;
            
            mActP = mActV * mActI; // Считаем Ватты
            
            // 3. Состояние выхода
            if (comma3 > 0) {
                mOutputState = (dataPart.substring(comma2 + 1, comma3) == "1");
            } else {
                mOutputState = (dataPart.substring(comma2 + 1) == "1");
            }

            // 4. ИНТЕЛЛЕКТУАЛЬНЫЙ АПГРЕЙД: Вытаскиваем уставки, если прибор их прислал
            if (comma4 > 0 && comma5 > 0) {
                float tarVVal = dataPart.substring(comma4 + 1, comma5).toFloat();
                mTarV = tarVVal / 100.0f; // Уставка напряжения из памяти БП
                
                float tarIVal = dataPart.substring(comma5 + 1).toFloat();
                mTarI = tarIVal / 1000.0f; // Уставка лимита тока из памяти БП
            }
        }
    }
}

// Установка целевого напряжения (:01w10=XXXX\n)
bool Dpm8650::setTargetVoltage(float voltage) {
    if (!mPortPtr) return false;
    
    mTarV = voltage; // Запоминаем локально для мгновенного ответа сокету
    
    uint16_t val = (uint16_t)(voltage * 100.0f);
    mPortPtr->printf(":01w10=%04u\n", val);
    return true;
}

// Установка лимита тока (:01w11=XXXX\n)
bool Dpm8650::setMaxCurrent(float current) {
    if (!mPortPtr) return false;
    
    mTarI = current; // Запоминаем локально для мгновенного ответа сокету
    
    uint16_t val = (uint16_t)(current * 1000.0f);
    mPortPtr->printf(":01w11=%04u\n", val);
    return true;
}

// Управление выходом (:01w12=X\n)
bool Dpm8650::setOutput(bool state) {
    if (!mPortPtr) return false;
    mPortPtr->printf(":01w12=%c\n", state ? '1' : '0');
    return true;
}
