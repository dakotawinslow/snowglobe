#pragma once

// #include "config.h"
#include "src/GraphicTypes.h"
#include "src/config.h"
#include <cmath>
#include <pico/stdlib.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static inline uint8_t hueCurve(uint16_t t) {
    return (t * (510 - t)) / 255;
}

inline Color hue8ToRgb(uint8_t hue) {
    Color    col;
    uint8_t  seg = hue / 85;                    // 0, 1, 2 (255 lands in seg 3, handled below)
    uint16_t t   = (hue - seg * 85) * 255 / 84; // 0..255 across the segment
    if (t > 255)
        t = 255; // guard for hue == 255
    uint8_t up   = hueCurve(t);
    uint8_t down = hueCurve(255 - t);

    switch (seg) {
    case 0:
        col.r = down;
        col.g = up;
        col.b = 0;
        break; // red -> green
    case 1:
        col.r = 0;
        col.g = down;
        col.b = up;
        break; // green -> blue
    default:
        col.r = up;
        col.g = 0;
        col.b = down;
        break; // blue -> red
    }
    return col;
}

class Draw {
public:
    Draw();
    void setBuf(uint16_t *pFrameBuffer);
    void setSpriteSheet(Color565 *pSheet);
    void setPixel(Pixel pPixel);
    void line(Line pLine);
    void rect(Rect pRect);
    // void circle(Circle pCircle);
    void fill(Color pColor);
    void gradRectV(Rect pRect, Color pColorEnd);
    void blitSprite(BlitSprite pBlit);
    void text(Text pText);
    void cellLine(uint16_t pData[15], uint8_t pY, Color pAlive, Color pDead);
    void spokeAnim(int pNumSpokes, float pAngle, float pOff);

private:
    // Color565 blend(Color565 pBg, Color565 pFg, uint8_t pAlpha);
    // Tile getTile(Point pos);
    // void setPixel(Pixel pPixel);
    // void hline(Line pLine);
    // void vline(Line pLine);
    // void sline(Line pLine);
    // void markBboxDirty(Bbox pBbox);
    // void markTileDirty(Tile pTile);
    // Color getPixel(Pixel pPixel);
    // WindowView getWindow(Bbox pBbox);
    Color565       *mFrameBuf;
    const Color565 *mSpriteSheet;
    // Font mFont;
    // TileDirtMap mTileDirtMap;
    void fastPixel(uint8_t pX, uint8_t pY, Color565 pColor);
    void fastHline(uint8_t pX0, uint8_t pX1, uint8_t pY, Color565 pColor);
    void fast2line(const uint16_t *pData, uint8_t pY, Color565 p0Color,
                   Color565 p1Color);
    void fastVline(uint8_t pY0, uint8_t pY1, uint8_t pX, Color565 pColor);
    void fastSline(uint8_t pX0, uint8_t pX1, uint8_t pY0, uint8_t pY1,
                   Color565 pColor);
    void fastBlit(Color565 *pSpriteArray, int pDestIdx, int pWidth, int pHeight,
                  SpriteTransform pTransform);
};