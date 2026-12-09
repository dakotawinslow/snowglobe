#include "Draw.h"
#include "src/GraphicTypes.h"
#include <cstdint>

Draw::Draw() {
}

void Draw::setBuf(uint16_t *pFrameBuffer) {
    mFrameBuf = pFrameBuffer;
}

void Draw::setSpriteSheet(Color565 *pSheet) {
    mSpriteSheet = pSheet;
}

void Draw::fastPixel(uint8_t pX, uint8_t pY, Color565 pColor) {
    int i        = pY * DISP_COLS + pX;
    mFrameBuf[i] = pColor;
}

void Draw::fastHline(uint8_t pX0, uint8_t pX1, uint8_t pY, Color565 pColor) {
    uint32_t wideColor =
        (static_cast<uint32_t>(pColor) | static_cast<uint32_t>(pColor) << 16);
    int point = (pY * DISP_COLS) + pX0;
    int end   = (pY * DISP_COLS) + pX1;
    if (pX0 % 2 == 1) {
        mFrameBuf[point] = pColor;
        point++;
    }
    for (point; point < end - 1; point += 2) {
        memcpy(&mFrameBuf[point], &wideColor, 4);
    }
    if (point < end) {
        mFrameBuf[point] = pColor;
    }
}

void Draw::fastVline(uint8_t pY0, uint8_t pY1, uint8_t pX, Color565 pColor) {
    int point = (pY0 * DISP_COLS) + pX;
    int end   = (pY1 * DISP_COLS) + pX;

    for (; point < end; point += DISP_COLS) {
        mFrameBuf[point] = pColor;
    }
}

void Draw::fastSline(uint8_t pX0, uint8_t pX1, uint8_t pY0, uint8_t pY1,
                     Color565 pColor) {
    int x0 = pX0, x1 = pX1;
    int y0 = pY0, y1 = pY1;

    int dx  = abs(x1 - x0);
    int dy  = -abs(y1 - y0);
    int sx  = x0 < x1 ? 1 : -1;
    int sy  = y0 < y1 ? 1 : -1;
    int err = dx + dy;

    while (true) {
        fastPixel(x0, y0, pColor);
        if (x0 == x1 && y0 == y1)
            break;
        int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0  += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0  += sy;
        }
    }
}

void Draw::fast2line(const uint16_t *pData, uint8_t pY, Color565 p0Color,
                     Color565 p1Color) {
    // write colors into the buffer, 0 or 1 per pixel
    // pData must be DISP_COLS / 16 entries long (15 on our hardware)
    Color565 pal[2]     = {p0Color, p1Color};
    int      framePoint = DISP_COLS * pY;
    for (int dataPoint = 0; dataPoint < (DISP_COLS / 16); dataPoint++) {
        uint16_t block = pData[dataPoint];
        if (block == 0) {
            int end = framePoint + 16;
            for (; framePoint < end; framePoint++) {
                mFrameBuf[framePoint] = p0Color;
            }
        } else if (block == 0xFFFF) {
            int end = framePoint + 16;
            for (; framePoint < end; framePoint++) {
                mFrameBuf[framePoint] = p1Color;
            }
        } else {
            for (int i = 0; i < 16; i++) {
                int bit               = (block >> i) & 0x0001;
                mFrameBuf[framePoint] = pal[bit];
                framePoint++;
            }
        }
    }
}

void Draw::fastBlit(Color565 *pSpriteArray, int pDestIdx, int pWidth,
                    int pHeight, SpriteTransform pTransform) {
    // pWidth/pHeight = sprite size as stored in the sheet.
    // Dest is always written row-major; 90/270 variants swap its dimensions.
    int srcOffset, srcStep, rowAdvance;
    int destW = pWidth, destH = pHeight;

    switch (pTransform) {
    case ROT90: // clockwise
        srcOffset  = (pHeight - 1) * pWidth;
        srcStep    = -pWidth;
        rowAdvance = 1;
        destW      = pHeight;
        destH      = pWidth;
        break;
    case ROT180:
        srcOffset  = (pHeight - 1) * pWidth + pWidth - 1;
        srcStep    = -1;
        rowAdvance = -pWidth;
        break;
    case ROT270: // counter-clockwise
        srcOffset  = pWidth - 1;
        srcStep    = pWidth;
        rowAdvance = -1;
        destW      = pHeight;
        destH      = pWidth;
        break;
    case FLIP: // mirror horizontally
        srcOffset  = pWidth - 1;
        srcStep    = -1;
        rowAdvance = pWidth;
        break;
    case FLIP90: // flip, then rotate clockwise
        srcOffset  = (pHeight - 1) * pWidth + pWidth - 1;
        srcStep    = -pWidth;
        rowAdvance = -1;
        destW      = pHeight;
        destH      = pWidth;
        break;
    case FLIP180: // mirror vertically
        srcOffset  = (pHeight - 1) * pWidth;
        srcStep    = 1;
        rowAdvance = -pWidth;
        break;
    case FLIP270: // flip, then rotate counter-clockwise (a transpose)
        srcOffset  = 0;
        srcStep    = pWidth;
        rowAdvance = 1;
        destW      = pHeight;
        destH      = pWidth;
        break;
    case NORMAL:
    default:
        srcOffset  = 0;
        srcStep    = 1;
        rowAdvance = pWidth;
        break;
    }

    // After destW pixels, srcIdx = rowStart + destW*srcStep; jump to the next
    // row start.
    const int sourceStride = rowAdvance - destW * srcStep;
    const int destStride   = DISP_COLS - destW;
    const int destEnd      = pDestIdx + destH * DISP_COLS;

    Color565 *srcIdx  = pSpriteArray + srcOffset;
    int       destIdx = pDestIdx;

    for (; destIdx < destEnd; destIdx += destStride) {
        const int destRowEnd = destIdx + destW;
        for (; destIdx < destRowEnd; destIdx++) {
            if (*srcIdx != CHROMAKEY) {
                mFrameBuf[destIdx] = *srcIdx;
            }
            srcIdx += srcStep;
        }
        srcIdx += sourceStride;
    }
}

void Draw::blitSprite(BlitSprite pBlit) {
    int dest = Point{(uint8_t)(pBlit.topLeft.x + pBlit.sprite.offset.w),
                     (uint8_t)(pBlit.topLeft.y + pBlit.sprite.offset.h)}
                   .toIndex();
    fastBlit(pBlit.sprite.spriteArray, dest, pBlit.sprite.size.w,
             pBlit.sprite.size.h, pBlit.transform);
}

void Draw::setPixel(Pixel pPixel) {
    fastPixel(pPixel.point.x, pPixel.point.y, pPixel.color.to565());
}

void Draw::line(Line pLine) {
    if (pLine.start == pLine.end) {
        return;
    }
    if (pLine.start.x > pLine.end.x) {
        Point swap  = pLine.start;
        pLine.start = pLine.end;
        pLine.end   = swap;
    }
    if (pLine.start.y == pLine.end.y) {
        fastHline(pLine.start.x, pLine.end.x, pLine.start.y,
                  pLine.color.to565());
    } else if (pLine.start.x == pLine.end.x) {
        fastVline(pLine.start.y, pLine.end.y, pLine.start.x,
                  pLine.color.to565());
    } else {
        fastSline(pLine.start.x, pLine.end.x, pLine.start.y, pLine.end.y,
                  pLine.color.to565());
    }
}

void Draw::rect(Rect pRect) {
    Color565 color = pRect.color.to565();
    uint8_t  x1    = pRect.bbox.xmin;
    uint8_t  x2    = pRect.bbox.xmax;
    uint8_t  y1    = pRect.bbox.ymin;
    uint8_t  y2    = pRect.bbox.ymax;
    if (pRect.filled) {
        // Make a stack of fastHlines
        for (; y1 < y2; y1++) {
            fastHline(x1, x2, y1, color);
        }
    } else {
        // 4 lines, thickness 1
        fastHline(x1, x2, y1, color);
        fastHline(x1, x2, y2, color);
        fastVline(y1, y2, x1, color);
        fastVline(y1, y2, x2, color);
    }
}

void Draw::gradRectV(Rect pRect, Color pColorEnd) {

    uint8_t r, g, b;

    uint8_t x1 = pRect.bbox.xmin;
    uint8_t x2 = pRect.bbox.xmax;
    uint8_t y1 = pRect.bbox.ymin;
    uint8_t y2 = pRect.bbox.ymax;

    int   height = y2 - y1;
    Color lineColor;
    float deltaR, deltaG, deltaB;

    if (y1 == y2) {
        fastHline(x1, x2, y1, pRect.color.to565());
        return;
    }

    deltaR = (float)(pColorEnd.r - pRect.color.r) / (height);
    deltaG = (float)(pColorEnd.g - pRect.color.g) / (height);
    deltaB = (float)(pColorEnd.b - pRect.color.b) / (height);

    for (int i = 0; y1 < y2; y1++) {
        lineColor.r = pRect.color.r + (int8_t)(deltaR * i);
        lineColor.g = pRect.color.g + (int8_t)(deltaG * i);
        lineColor.b = pRect.color.b + (int8_t)(deltaB * i);

        fastHline(x1, x2, y1, lineColor.to565());
        i++;
    }
}

void Draw::fill(Color pColor) {
    Color565 col = pColor.to565();
    for (int i = 0; i < DISP_ROWS; i++) {
        fastHline(0, DISP_COLS, i, col);
    }
}

void Draw::cellLine(uint16_t pData[15], uint8_t pY, Color pAlive, Color pDead) {
    fast2line(pData, pY, pDead.to565(), pAlive.to565());
}

void Draw::spokeAnim(int pNumSpokes, float pAngle, float pOff) {
    int     rad    = 119;
    Point   center = {120, 120};
    Point   tip;
    Line    spoke;
    uint8_t hue;
    spoke.color = C_BLACK;

    spoke.start = center;
    for (int i = 0; i < pNumSpokes; i++) {
        tip.y     = 120 + (int8_t)(sinf(i * pAngle + pOff) * rad);
        tip.x     = 120 + (int8_t)(cosf(i * pAngle + pOff) * rad);
        spoke.end = tip;
        // hue8_to_rgb(((i * pAngle) / (float)(2 * M_PI)) * 255, &spoke.color.r,
        //             &spoke.color.g, &spoke.color.b);
        line(spoke);
    }
}
