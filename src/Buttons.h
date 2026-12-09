#pragma once

#include "buttons.pio.h"
#include "config.h"
#include "hardware/pio.h"
#include <cstdint>

static_assert(PIN_BUTTON_U == PIN_BUTTON_L + 1 && PIN_BUTTON_D == PIN_BUTTON_L + 2 && PIN_BUTTON_R == PIN_BUTTON_L + 3,
              "buttons.pio needs the button pins to be consecutive: L, U, D, R");

enum Button : uint8_t {
    BTN_L = 1 << 0,
    BTN_U = 1 << 1,
    BTN_D = 1 << 2,
    BTN_R = 1 << 3,
};

// Debounced buttons. Call update() once per game tick, then query.
class Buttons {
public:
    void init(float pDebounceMs = 8.0f) {
        uint offset;
        bool success = pio_claim_free_sm_and_add_program_for_gpio_range(&buttons_program, &mPio, &mSm, &offset, PIN_BUTTON_L, 4, true);
        hard_assert(success);
        buttons_program_init(mPio, mSm, offset, PIN_BUTTON_L, pDebounceMs);
    }
    void update() {
        uint8_t now = ~mPio->rxf_putget[mSm][0] & 0xF; // active low -> 1 = held
        mPressed    = now & ~mHeld;
        mReleased   = mHeld & ~now;
        mHeld       = now;
    }
    // down right now
    bool held(Button pButton) const {
        return mHeld & pButton;
    }
    // went down since the previous update()
    bool pressed(Button pButton) const {
        return mPressed & pButton;
    }
    // went up since the previous update()
    bool released(Button pButton) const {
        return mReleased & pButton;
    }

private:
    PIO     mPio      = nullptr;
    uint    mSm       = 0;
    uint8_t mHeld     = 0;
    uint8_t mPressed  = 0;
    uint8_t mReleased = 0;
};
