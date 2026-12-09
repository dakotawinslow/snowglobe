#pragma once

#include "src/Draw.h"
#include "src/config.h"
#include <algorithm>
#include <bitset>
#include <cstdint>

#define NUM_FLAKES 1500

// The simulation runs on a grid that is SNOW_SCALE times coarser than the
// screen. Each sim cell covers a SNOW_SCALE x SNOW_SCALE block of pixels.
#define SNOW_SCALE (2)
#define SNOW_COLS  (DISP_COLS / SNOW_SCALE)
#define SNOW_ROWS  (DISP_ROWS / SNOW_SCALE)

enum Direction : uint8_t { S  = 0,
                           SE = 1,
                           E  = 2,
                           NE = 3,
                           N  = 4,
                           NW = 5,
                           W  = 6,
                           SW = 7 };

struct CellOffset {
    int x;
    int y;
};

struct Neighbor {
    CellOffset left;
    CellOffset down;
    CellOffset right;
};

constexpr Neighbor dirToNeighbors(Direction pDir) {
    Neighbor n{};
    switch (pDir) {
    case SE:
        n.left  = {0, 1};
        n.down  = {1, 1};
        n.right = {1, 0};
        break;
    case E:
        n.left  = {1, 1};
        n.down  = {1, 0};
        n.right = {1, -1};
        break;
    case NE:
        n.left  = {1, 0};
        n.down  = {1, -1};
        n.right = {0, -1};
        break;
    case N:
        n.left  = {1, -1};
        n.down  = {0, -1};
        n.right = {-1, -1};
        break;
    case NW:
        n.left  = {0, -1};
        n.down  = {-1, -1};
        n.right = {-1, 0};
        break;
    case W:
        n.left  = {-1, -1};
        n.down  = {-1, 0};
        n.right = {-1, 1};
        break;
    case SW:
        n.left  = {-1, 0};
        n.down  = {-1, 1};
        n.right = {0, 1};
        break;
    case S:
    default:
        n.left  = {-1, 1};
        n.down  = {0, 1};
        n.right = {1, 1};
        break;
    }
    return n;
}

struct Snowflake {
    Point     point; // in sim-grid coordinates (0..SNOW_COLS-1)
    uint8_t   thresh;
    Direction dir;

    // Top-left screen pixel of this flake's sim cell.
    constexpr Point screenPoint() const {
        return {static_cast<uint8_t>(point.x * SNOW_SCALE),
                static_cast<uint8_t>(point.y * SNOW_SCALE)};
    }

    static constexpr bool comp_thr(const Snowflake &pA, const Snowflake &pB) {
        return (pA.thresh < pB.thresh);
    }
};

class CollisionGrid {
public:
    CollisionGrid() {
        reset();
    }

    void reset() {
        mCells.set();
        for (int gy = 0; gy < SNOW_ROWS; gy++) {
            // Intersect the screen-circle span of every pixel row in this
            // cell's block, so a cell is open only if its whole block is
            // on screen.
            int s = 0;
            int e = DISP_COLS;
            for (int r = gy * SNOW_SCALE; r < (gy + 1) * SNOW_SCALE; r++) {
                // screen_circle holds flat framebuffer indices; make them x.
                s = std::max(s, int(screen_circle.lines[r].start) - r * DISP_COLS);
                e = std::min(e, int(screen_circle.lines[r].end) - r * DISP_COLS);
            }
            int gx = (s + SNOW_SCALE - 1) / SNOW_SCALE;
            for (; (gx + 1) * SNOW_SCALE <= e; gx++) {
                mCells.reset(gy * SNOW_COLS + gx);
            }
        }
    }
    // Out-of-range coordinates (including negatives, which wrap to huge uints)
    // count as blocked.
    bool get(uint pX, uint pY) const {
        if (pX >= SNOW_COLS || pY >= SNOW_ROWS) {
            return true;
        }
        return mCells[pY * SNOW_COLS + pX];
    }
    void put(uint pX, uint pY, bool pVal) {
        if (pX >= SNOW_COLS || pY >= SNOW_ROWS) {
            return;
        }
        mCells[pY * SNOW_COLS + pX] = pVal;
    }

private:
    std::bitset<SNOW_ROWS * SNOW_COLS> mCells;
};

class Snow {
public:
    Snow();
    ~Snow();
    void init();
    void step();
    void setGravity(Direction pGravity) {
        mGravity = pGravity;
        mColGrid.reset();
    }
    void addEnergy(uint8_t pJolt) {
        if ((mEnergy + pJolt) < 256) {
            mEnergy += pJolt;
        } else {
            mEnergy = 255;
        }
    }
    uint8_t getEnergy() {
        return mEnergy;
    }
    constexpr int flakeCount() {
        return NUM_FLAKES;
    }
    const Snowflake *getFlakes() {
        return mFlakes;
    };

private:
    void doHighEnergy(int pIdx, int pSpeed);
    void doLowEnergy(int pIdx);

    Snowflake     mFlakes[NUM_FLAKES];
    CollisionGrid mColGrid;
    uint8_t       mEnergy;
    Direction     mGravity;
};
