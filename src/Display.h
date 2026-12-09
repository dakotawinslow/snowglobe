#pragma once

#include "hardware/dma.h"
#include "hardware/gpio.h"
#include "hardware/spi.h"
#include "pico/stdlib.h"
#include "src/gc9a01a.h"
#include "stdio.h"
#include <pico/types.h>

// Experimental: dim the screen by PWMing the panel's power switch.
// Comment out to remove all of it from the build.
#define SCREEN_DIMMING

struct DisplayParams {
    spi_inst_t *spiBus;
    uint        clkPin;
    uint        csPin;
    uint        sdaPin;
    uint        dcPin;
    uint        rstPin;
    uint        pwrPin; // gate of the P-FET power switch: low = powered
    uint        baudrate;
    uint        screenw;
    uint        screenh;
};

class Display {
public:
    Display();
    void init(DisplayParams *pParams); // one-time setup; leaves the display on
    void on();                         // power up, reset and configure the panel (blocks ~200 ms+)
    void off();                        // finish any transfer, then cut power to the panel
    void writeFB(uint16_t *pFB, int pLen);
    void fill(uint16_t *pColor);
    void wait();
#ifdef SCREEN_DIMMING
    // Fraction of time the panel is powered: 0xFFFF = always on, 0 = never.
    // Kept across off()/on().
    void setPwrLevel(uint16_t pPwrLevel);
#endif

private:
    void sendCommand(uint8_t *pData, uint8_t pLen);
    void sendWriteHeader();
#ifdef SCREEN_DIMMING
    void applyPwrLevel();

    static constexpr uint32_t kPwrPwmHz = 500;
    uint16_t                  mPwrLevel = 0xFFFF;
#endif

    DisplayParams *mParams;
    int            mDMA;
    bool           mOn = false;
};