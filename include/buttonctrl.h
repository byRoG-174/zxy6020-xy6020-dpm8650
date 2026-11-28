#ifndef BUTTONCTRL_H
#define BUTTONCTRL_H

#include <Arduino.h>
#include "PowerSupply.h"

class ButtonCtrl {
private:
    PowerSupply& mPsu;
    
    int8_t mPinUp;
    int8_t mPinDown;
    int8_t mPinOk;

    unsigned long mLastDebounceTimeUp;
    unsigned long mLastDebounceTimeDown;
    unsigned long mLastDebounceTimeOk;
    
    bool mLastStateUp;
    bool mLastStateDown;
    bool mLastStateOk;

public:
    ButtonCtrl(PowerSupply& psu, int8_t pin_up = 1, int8_t pin_down = 2, int8_t pin_ok = 3);
    
    void init();
    void task();
};

#endif // BUTTONCTRL_H
