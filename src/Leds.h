#pragma once

#include "config.h"
#include "hardware/gpio.h"
#include "hardware/pwm.h"

class LED {
public:
    constexpr LED(int pLEDPin) : mPin(pLEDPin) {
    }
    void init() {
        gpio_set_function(mPin, GPIO_FUNC_PWM);
        pwm_set_enabled(pwm_gpio_to_slice_num(mPin), true);
        pwm_set_gpio_level(mPin, mBrightness);
    }
    uint16_t getBrightness() {
        return mBrightness;
    }
    void setBrightness(uint16_t pBright) {
        mBrightness = pBright;
        if (mOn)
            pwm_set_gpio_level(mPin, mBrightness);
    }
    bool getState() {
        return mOn;
    }
    void setState(bool pOn) {
        mOn = pOn;
        mOn ? pwm_set_gpio_level(mPin, mBrightness) : pwm_set_gpio_level(mPin, 0);
    }

private:
    int      mPin;
    uint16_t mBrightness = 0;
    bool     mOn         = false;
};

class PanelLEDs {
public:
    constexpr PanelLEDs(int pLED0, int pLED1, int pLED2, int pLED3) : mLEDs{LED(pLED0), LED(pLED1), LED(pLED2), LED(pLED3)} {
    }
    void init() {
        mLEDs[0].init();
        mLEDs[1].init();
        mLEDs[2].init();
        mLEDs[3].init();
    }
    uint8_t getLEDs() {
        uint8_t ret   = mLEDs[3].getState();
        ret         <<= 1;
        ret          |= mLEDs[2].getState();
        ret         <<= 1;
        ret          |= mLEDs[1].getState();
        ret         <<= 1;
        ret          |= mLEDs[0].getState();
        return ret;
    }
    void setLEDs(uint8_t pBitMask) {
        mLEDs[0].setState(pBitMask & 1);
        pBitMask >>= 1;
        mLEDs[1].setState(pBitMask & 1);
        pBitMask >>= 1;
        mLEDs[2].setState(pBitMask & 1);
        pBitMask >>= 1;
        mLEDs[3].setState(pBitMask & 1);
    }
    void setAllBrightness(uint16_t pBright) {
        mLEDs[0].setBrightness(pBright);
        mLEDs[1].setBrightness(pBright);
        mLEDs[2].setBrightness(pBright);
        mLEDs[3].setBrightness(pBright);
    }
    bool getLED(uint8_t pIdx) {
        return mLEDs[pIdx & 3].getState();
    }
    void setLED(uint8_t pIdx, bool pOn) {
        mLEDs[pIdx & 3].setState(pOn);
    }

private:
    LED mLEDs[4];
};