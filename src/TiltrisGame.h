#pragma once
#include "src/BaseGame.h"

class TiltrisGame : public BaseGame {
public:
    void init(Draw *pDraw, PanelLEDs *pLEDs, Buttons *pButtons, Stk8328c *pAccel) override {
        BaseGame::init(pDraw, pLEDs, pButtons, pAccel); // keep this first

        // TODO: set up (or reset) game state
    }
    void step() override {
        // TODO: read inputs, update the game, draw the frame
    }
    bool inactive() override {
        // TODO: return true when the game is over or abandoned
        return false;
    }

private:
    // TODO: game state
};
