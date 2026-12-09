#pragma once

#include "config.h"
#include <cstdint>
#include <stdint.h>

using Color565 = uint16_t;

struct Color {
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t a;

    constexpr Color565 to565() const {
        return static_cast<Color565>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) |
                                     (b >> 3));
    }

    static constexpr Color from565(Color565 c) {
        const uint8_t r5 = static_cast<uint8_t>((c >> 11) & 0x1F);
        const uint8_t g6 = static_cast<uint8_t>((c >> 5) & 0x3F);
        const uint8_t b5 = static_cast<uint8_t>(c & 0x1F);
        return {static_cast<uint8_t>((r5 << 3) | (r5 >> 2)),
                static_cast<uint8_t>((g6 << 2) | (g6 >> 4)),
                static_cast<uint8_t>((b5 << 3) | (b5 >> 2)), 0xFF};
    }

}; // 4

struct Delta {
    int16_t x;
    int16_t y;

    friend bool operator==(const Delta &a, const Delta &b) {
        return (a.x == b.x && a.y == b.y);
    }
};

struct Point {
    uint8_t x;
    uint8_t y;

    friend bool operator==(const Point &a, const Point &b) {
        return (a.x == b.x && a.y == b.y);
    }
    friend Point operator+(const Point &a, const Point &b) {
        return {static_cast<uint8_t>(a.x + b.x),
                static_cast<uint8_t>(a.y + b.y)};
    }
    friend constexpr Delta operator-(const Point &a, const Point &b) {
        return {static_cast<int16_t>(a.x - b.x),
                static_cast<int16_t>(a.y - b.y)};
    }
    constexpr int toIndex() const {
        return (y * DISP_COLS) + x;
    }
    static constexpr Point fromIndex(int pIdx) {
        return {static_cast<uint8_t>(pIdx % DISP_COLS),
                static_cast<uint8_t>(pIdx / DISP_COLS)};
    }
}; // 2

struct Bbox;

struct Box {
    uint8_t w;
    uint8_t h;

    static constexpr Box fromBbox(Bbox pBbox);

}; // 2

struct Bbox {
    union {
        struct {
            Point topLeft, botRight;
        };
        struct {
            uint8_t xmin, ymin, xmax, ymax;
        };
    };

    static constexpr Bbox fromSize(Point pStart, Box pSize) {
        Point tl = pStart;
        Point br = {.x = static_cast<uint8_t>(pStart.x + pSize.w),
                    .y = static_cast<uint8_t>(pStart.y + pSize.h)};
        return {tl, br};
    }

    const uint8_t w() {
        return botRight.x - topLeft.x;
    }
    const uint8_t h() {
        return botRight.y - topLeft.y;
    }
}; // 4

constexpr Box Box::fromBbox(Bbox pBbox) {
    Delta delta = pBbox.botRight - pBbox.topLeft;
    return {static_cast<uint8_t>(delta.x), static_cast<uint8_t>(delta.y)};
}

struct Pixel {
    Color color; // 4
    Point point; // 2
}; // 8

struct WindowView {
    Bbox   bbox; // 4
    Color *data; // 4*i
};

struct Line {
    Color   color;
    Point   start;
    Point   end;
    uint8_t thickness;
};

struct Rect {
    Color color;
    Bbox  bbox;
    bool  filled;
};

struct Circle {
    Color   color;
    Point   center;
    uint8_t radius;
    bool    filled;
};

enum SpriteTransform {
    NORMAL,
    ROT90,
    ROT180,
    ROT270,
    FLIP,
    FLIP90,
    FLIP180,
    FLIP270
};

struct Sprite // for sprites in the library
{
    Color565 *spriteArray;
    Box       size;
    Box       offset;
};

struct BlitSprite // for a sprite-blitting command
{
    Sprite          sprite;
    Point           topLeft;
    SpriteTransform transform = NORMAL;

    constexpr Bbox bbox() const {
        switch (transform) {
        case NORMAL:
        case FLIP:
        case ROT180:
        case FLIP180:
            return Bbox::fromSize(topLeft, sprite.size);
        default:
            return Bbox::fromSize(topLeft, {sprite.size.h, sprite.size.w});
        }
    }
};

struct Glyph {
    uint16_t offset;
    Box      shape;
    int8_t   v_offset;
    uint8_t  advance;
};

struct Font {
    const uint8_t *data;
    const char     firstChar = '0';
    const uint8_t  lineheight;
    const uint8_t  ascent;
    const Glyph   *glyphs; // In ASCII order beginning with 0
};

struct Text {
    Color       color;
    Point       start;
    const char *text;
};

struct Tile {
    Point point;
};

struct TileDirtMap {
    uint16_t rows[16];
};
