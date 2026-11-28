#ifndef ModbusMaster_h
#define ModbusMaster_h

#include <Arduino.h>
#include <Stream.h>

class ModbusMaster {
public:
  enum ResultCode {
    kSuccess = 0,
    kTimeout,
    kInvalidResponse,
    kException,
    kCRCError,
    kBufferOverflow,
    kNotConnected
  };

  typedef bool (*Callback)(ResultCode event, uint16_t transactionId, void *context);

  ModbusMaster();
  void begin(uint8_t slaveId, Stream &serial);
  
  bool readHreg(uint16_t address, uint16_t count, Callback cb, void *ctx);
  bool writeHreg(uint16_t address, uint16_t value, Callback cb, void *ctx);
  void task(); 
  
  uint16_t getResponseBuffer(uint8_t index);
  uint8_t getCommand() const { return _currentFuncCode; }

private:
  uint16_t calculateCRC(uint8_t *buffer, uint8_t length);

  uint8_t _slaveId;
  Stream *_serial;
  uint16_t _transactionId;
  ResultCode _lastResult;
  
  uint8_t _buffer[256];
  uint16_t _responseLength;
  unsigned long _timeoutStart;
  bool _pending;

  Callback _currentCb;
  void *_currentCtx;
  uint8_t _currentFuncCode;
};

#endif
