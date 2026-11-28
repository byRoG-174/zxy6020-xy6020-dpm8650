#include "modbus/ModbusMaster.h"
#include <string.h>

ModbusMaster::ModbusMaster() 
  : _slaveId(0), _serial(nullptr), _transactionId(0), 
    _lastResult(kNotConnected), _responseLength(0), 
    _pending(false), _currentCb(nullptr), _currentCtx(nullptr), _currentFuncCode(0) {}

void ModbusMaster::begin(uint8_t slaveId, Stream &serial) {
  _slaveId = slaveId;
  _serial = &serial;
  _lastResult = kSuccess;
}

uint16_t ModbusMaster::calculateCRC(uint8_t *buffer, uint8_t length) {
  uint16_t crc = 0xFFFF;
  for (int i = 0; i < length; i++) {
    crc ^= buffer[i];
    for (int j = 0; j < 8; j++) {
      if (crc & 0x0001) crc = (crc >> 1) ^ 0xA001;
      else crc >>= 1;
    }
  }
  return crc;
}
bool ModbusMaster::readHreg(uint16_t address, uint16_t count, Callback cb, void *ctx) {
  if (!_serial || _pending) return false;
  
  // 🔥 Защита от переполнения: count не должен приводить к выходу за 256 байт
  uint16_t calculatedLength = 5 + (count * 2);
  if (calculatedLength > 256) return false;

  _currentCb = cb;
  _currentCtx = ctx;
  _currentFuncCode = 0x03;
  _responseLength = calculatedLength; 

  uint8_t buffer[8];
  buffer[0] = _slaveId;       
  buffer[1] = _currentFuncCode;           
  buffer[2] = (address >> 8) & 0xFF;
  buffer[3] = address & 0xFF;
  buffer[4] = (count >> 8) & 0xFF;
  buffer[5] = count & 0xFF;
  
  uint16_t crc = calculateCRC(buffer, 6);
  buffer[6] = crc & 0xFF;
  buffer[7] = (crc >> 8) & 0xFF;

  while(_serial->available()) _serial->read(); 
  _serial->write(buffer, 8);
  _pending = true;
  _timeoutStart = millis();
  
  return true;
}

bool ModbusMaster::writeHreg(uint16_t address, uint16_t value, Callback cb, void *ctx) {
  if (!_serial || _pending) return false;

  _currentCb = cb;
  _currentCtx = ctx;
  _currentFuncCode = 0x06;
  _responseLength = 8; 

  uint8_t buffer[8];
  buffer[0] = _slaveId;       
  buffer[1] = _currentFuncCode;           
  buffer[2] = (address >> 8) & 0xFF;
  buffer[3] = address & 0xFF;
  buffer[4] = (value >> 8) & 0xFF;
  buffer[5] = value & 0xFF;

  uint16_t crc = calculateCRC(buffer, 6);
  buffer[6] = crc & 0xFF;
  buffer[7] = (crc >> 8) & 0xFF;

  while(_serial->available()) _serial->read(); 
  _serial->write(buffer, 8);
  _pending = true;
  _timeoutStart = millis();

  return true;
}
void ModbusMaster::task() {
  if (!_pending) return;

  if (millis() - _timeoutStart > 200) {
    _pending = false;
    if (_currentCb) _currentCb(kTimeout, _transactionId, _currentCtx);
    return;
  }

  if (_serial->available() >= _responseLength) {
    uint8_t i = 0;
    // 🔥 Защита памяти: i никогда не превысит размер физического массива _buffer (256)
    while (_serial->available() > 0 && i < _responseLength && i < 256) {
      _buffer[i++] = _serial->read();
    }

    _pending = false;

    if (_buffer[0] != _slaveId || _buffer[1] != _currentFuncCode) {
      if (_currentCb) _currentCb(kInvalidResponse, _transactionId, _currentCtx);
      return;
    }

    uint16_t receivedCRC = _buffer[_responseLength - 2] | (_buffer[_responseLength - 1] << 8);
    uint16_t calculatedCRC = calculateCRC(_buffer, _responseLength - 2);

    if (receivedCRC != calculatedCRC) {
      if (_currentCb) _currentCb(kCRCError, _transactionId, _currentCtx);
      return;
    }

    if (_currentCb) {
      _currentCb(kSuccess, _transactionId, _currentCtx);
    }
  }
}

uint16_t ModbusMaster::getResponseBuffer(uint8_t index) {
  if (_currentFuncCode == 0x03) {
    uint8_t byteOffset = 3 + (index * 2);
    if (byteOffset + 1 < _responseLength && byteOffset + 1 < 256) {
      return (_buffer[byteOffset] << 8) | _buffer[byteOffset + 1];
    }
  }
  return 0;
}
