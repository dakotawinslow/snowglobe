#pragma once

#include "src/Buttons.h"
#include "src/Draw.h"
#include "src/Leds.h"
#include "src/Stk8328c.h"

// Common interface for everything the main loop can run.
class BaseGame {
public:
    virtual ~BaseGame() = default;

    // Set up (or reset) the game. Overrides must call BaseGame::init() first.
    virtual void init(Draw *pDraw, PanelLEDs *pLEDs, Buttons *pButtons, Stk8328c *pAccel) {
        mDraw    = pDraw;
        mLEDs    = pLEDs;
        mButtons = pButtons;
        mAccel   = pAccel;
    }
    // Run and draw one frame. The main loop updates the buttons before calling
    // this; games read the accelerometer themselves.
    virtual void step()     = 0;
    // True when the game is ready to be stopped and torn down.
    virtual bool inactive() = 0;

protected:
    Draw      *mDraw    = nullptr;
    PanelLEDs *mLEDs    = nullptr;
    Buttons   *mButtons = nullptr;
    Stk8328c  *mAccel   = nullptr;
};
