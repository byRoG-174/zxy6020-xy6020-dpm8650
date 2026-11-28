#include "buttonctrl.h"

ButtonCtrl::ButtonCtrl(PowerSupply& psu, int8_t pin_up, int8_t pin_down, int8_t pin_ok)
    : mPsu(psu)
    , mPinUp(pin_up)
    , mPinDown(pin_down)
    , mPinOk(pin_ok)
    , mLastDebounceTimeUp(0)
    , mLastDebounceTimeDown(0)
    , mLastDebounceTimeOk(0)
    , mLastStateUp(HIGH)
    , mLastStateDown(HIGH)
    , mLastStateOk(HIGH)
{}

void ButtonCtrl::init() {
    pinMode(mPinUp, INPUT_PULLUP);
    pinMode(mPinDown, INPUT_PULLUP);
    pinMode(mPinOk, INPUT_PULLUP);
}

void ButtonCtrl::task() {
    unsigned long now = millis();
    const unsigned long debounceDelay = 50; 

    bool readingUp = digitalRead(mPinUp);
    if (readingUp != mLastStateUp) {
        mLastDebounceTimeUp = now;
    }
    if ((now - mLastDebounceTimeUp) > debounceDelay) {
        static bool stableStateUp = HIGH;
        if (stableStateUp == HIGH && readingUp == LOW) { 
            if (mPsu.isConnected()) {
                float currentV = mPsu.actualVoltage();
                mPsu.setTargetVoltage(currentV + 0.1f); 
            }
        }
        stableStateUp = readingUp;
    }
    mLastStateUp = readingUp;

    bool readingDown = digitalRead(mPinDown);
    if (readingDown != mLastStateDown) {
        mLastDebounceTimeDown = now;
    }
    if ((now - mLastDebounceTimeDown) > debounceDelay) {
        static bool stableStateDown = HIGH;
        if (stableStateDown == HIGH && readingDown == LOW) {
            if (mPsu.isConnected()) {
                float currentV = mPsu.actualVoltage();
                float newV = currentV - 0.1f;
                if (newV < 0) newV = 0;
                mPsu.setTargetVoltage(newV); 
            }
        }
        stableStateDown = readingDown;
    }
    mLastStateDown = readingDown;
    bool readingOk = digitalRead(mPinOk);
    if (readingOk != mLastStateOk) {
        mLastDebounceTimeOk = now;
    }
    if ((now - mLastDebounceTimeOk) > debounceDelay) {
        static bool stableStateOk = HIGH;
        if (stableStateOk == HIGH && readingOk == LOW) {
            if (mPsu.isConnected()) {
                bool currentState = mPsu.getOutputState(); 
                mPsu.setOutput(!currentState); 
            }
        }
        stableStateOk = readingOk;
    }
    mLastStateOk = readingOk;
}
