#pragma once
#include "assets/spritearrays.h"
#include "src/BaseGame.h"
#include "src/Display.h"
#include "src/Draw.h"
#include "src/GraphicTypes.h"
#include "src/Leds.h"
#include "src/Snow.h"
#include "src/config.h"
#include <cstdint>
#include <cstdio>

class SnowGame : public BaseGame {
public:
    void init(Draw *pDraw, PanelLEDs *pLEDs, Buttons *pButtons, Stk8328c *pAccel) override {
        BaseGame::init(pDraw, pLEDs, pButtons, pAccel);
        mAccelVec = {};
        mSnow.init();

        mBg.bbox     = {0, 0, DISP_COLS, DISP_ROWS};
        mBg.color    = {180, 180, 200};
        mBgGradColor = C_BLUE;

        mSpSantas[S][0]  = SPRITE_SANTA_S_1;
        mSpSantas[S][1]  = SPRITE_SANTA_S_2;
        mSpSantas[S][2]  = SPRITE_SANTA_S_3;
        mSpSantas[SE][0] = SPRITE_SANTA_SE_1;
        mSpSantas[SE][1] = SPRITE_SANTA_SE_2;
        mSpSantas[SE][2] = SPRITE_SANTA_SE_3;
        mSpSantas[E][0]  = SPRITE_SANTA_E_1;
        mSpSantas[E][1]  = SPRITE_SANTA_E_2;
        mSpSantas[E][2]  = SPRITE_SANTA_E_3;
        mSpSantas[NE][0] = SPRITE_SANTA_NE_1;
        mSpSantas[NE][1] = SPRITE_SANTA_NE_2;
        mSpSantas[NE][2] = SPRITE_SANTA_NE_3;
        mSpSantas[N][0]  = SPRITE_SANTA_N_1;
        mSpSantas[N][1]  = SPRITE_SANTA_N_2;
        mSpSantas[N][2]  = SPRITE_SANTA_N_3;
        mSpSantas[NW][0] = SPRITE_SANTA_NW_1;
        mSpSantas[NW][1] = SPRITE_SANTA_NW_2;
        mSpSantas[NW][2] = SPRITE_SANTA_NW_3;
        mSpSantas[W][0]  = SPRITE_SANTA_W_1;
        mSpSantas[W][1]  = SPRITE_SANTA_W_2;
        mSpSantas[W][2]  = SPRITE_SANTA_W_3;
        mSpSantas[SW][0] = SPRITE_SANTA_SW_1;
        mSpSantas[SW][1] = SPRITE_SANTA_SW_2;
        mSpSantas[SW][2] = SPRITE_SANTA_SW_3;

        mChair.sprite  = SPRITE_CHAIR;
        mChair.topLeft = {0, 0};
        mGifts.sprite  = SPRITE_GIFT_STACK;
        mGifts.topLeft = {0, 0};
        mSanta.topLeft = {0, 0};

        mSantaAnimStep    = 0;
        mSantaAnimTimeout = 0;

        mSnowFlakeRect.color  = C_WHITE;
        mSnowFlakeRect.filled = true;
        mGravTimeout          = 0;
        mGravity              = S;
        mSanta.sprite         = mSpSantas[S][0];

        mLEDTimeout = 0;
        mLEDPattern = 0b10101010;
        mLEDs->setLEDs(0);
    }
    void step() override {
        mAccel->read(mAccelVec); // keeps the last reading if the bus errors
        const float x = mAccelVec.x, y = mAccelVec.y;
        Direction   newGrav;
        if (!mGravTimeout && binDirection(x, y, &newGrav) && newGrav != mGravity) {
            mGravity     = newGrav;
            mGravTimeout = 15;
            mSnow.setGravity(mGravity);
            mSnow.addEnergy((uint8_t)((1 + (x * y)) * 40));
        }
        if (mGravTimeout) {
            mGravTimeout--;
        }
        if (!mSantaAnimTimeout) {
            mSantaAnimStep ?: mSantaAnimStep += 3;
            mSantaAnimStep    -= 1;
            mSantaAnimTimeout  = 10;
        }
        if (!mLEDTimeout) {
            mLEDs->setAllBrightness((uint16_t)((mSnow.getEnergy() << 1) | 3));
            mLEDPattern = rol8(mLEDPattern, 1);
            mLEDs->setLEDs(mLEDPattern);
            mLEDTimeout = 70 - (mSnow.getEnergy() >> 2);
        }
        mLEDTimeout--;
        mSantaAnimTimeout -= 1;
        mSanta.sprite      = mSpSantas[mGravity][mSantaAnimStep];

        mSnow.step();
        const Snowflake *flakes = mSnow.getFlakes();
        mDraw->gradRectV(mBg, mBgGradColor);
        mDraw->blitSprite(mGifts);
        mDraw->blitSprite(mChair);
        mDraw->blitSprite(mSanta);
        for (int i = 0; i < mSnow.flakeCount(); i++) {
            mSnowFlakeRect.bbox = Bbox::fromSize(flakes[i].screenPoint(), {2, 2});
            mDraw->rect(mSnowFlakeRect);
        }
    }
    bool inactive() override {
        return !(bool)(mSnow.getEnergy());
    }

private:
    bool binDirection(float pX, float pY, Direction *pOut) {
        constexpr float kDeadzone = 0.15f;   // g; below this, treat as flat
        constexpr float kTan22    = 0.4142f; // tan(22.5 deg)

        const float ax = fabsf(pX), ay = fabsf(pY);
        if (ax + ay < kDeadzone) {
            return false;
        } // cheap magnitude, no sqrt

        if (ay < ax * kTan22) {
            *pOut = (pX > 0) ? E : W;
        } // mostly along x
        else if (ax < ay * kTan22) {
            *pOut = (pY > 0) ? N : S;
        } // mostly along y
        else if (pX > 0) {
            *pOut = (pY > 0) ? NE : SE;
        } // diagonal
        else {
            *pOut = (pY > 0) ? NW : SW;
        }
        return true;
    }

    Stk8328c::Accel mAccelVec;
    uint8_t         mGravTimeout;
    uint8_t         mSantaAnimTimeout;
    uint8_t         mSantaAnimStep;
    Direction       mGravity;
    Snow            mSnow;
    Rect            mBg;
    Color           mBgGradColor;
    Sprite          mSpSantas[8][3];
    BlitSprite      mSanta;
    BlitSprite      mChair;
    BlitSprite      mGifts;
    Rect            mSnowFlakeRect;
    uint8_t         mLEDTimeout;
    uint8_t         mLEDPattern;
};