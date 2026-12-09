#pragma once

#include "GraphicTypes.h"
#include "config.h"
#include <array>
#include <stdint.h>
// #include "Snow.h"

#define VECTORGRID_W    (DISP_COLS / 16)
#define VECTORGRID_H    (DISP_ROWS / 16)
#define VECTORGRID_LEN  VECTORGRID_H *VECTORGRID_W
#define BARRIERGRID_W   (DISP_COLS / 16)
#define BARRIERGRID_LEN (BARRIERGRID_W * DISP_ROWS)

enum Direction : uint8_t { S,
                           SE,
                           E,
                           NE,
                           N,
                           NW,
                           W,
                           SW };

constexpr const int dirToNeighbors(Direction pDir) {
    switch (pDir) {
    case SE:
        return DISP_COLS + 1;
        break;
    case E:
        return 1;
        break;
    case NE:
        return -DISP_COLS + 1;
        break;
    case N:
        return -DISP_COLS;
        break;
    case NW:
        return -DISP_COLS - 1;
        break;
    case W:
        return -1;
        break;
    case SW:
        return DISP_COLS - 1;
        break;
    case S:
    default:
        return DISP_COLS;
        break;
    }
}

struct DirectionCell {
    Direction direction;
    uint8_t   theshold;
};

struct DirectionMap {
    DirectionCell cells[VECTORGRID_LEN];
    // uint8_t thresholds[];

    DirectionCell getCell(uint8_t pX, uint8_t pY) {
        return cells[(pY * VECTORGRID_W) + pX];
    }

    DirectionCell getVecFromScreen(uint8_t pX, uint8_t pY) {
        return getCell(pX >> 4, pY >> 4);
    }
};

struct Snowflake {
    inline static Color color = C_WHITE;

    Direction direction;
    bool      landed;
    Point     point;
    uint32_t  inertia;
};

struct Barriers {
    uint16_t blocks[BARRIERGRID_LEN];

    bool get(std::size_t i) const {
        if (i >= DISP_ROWS * DISP_COLS) {
            return true;
        }
        return (blocks[i >> 4] >> (i & 15)) & 1;
    }
    void set(std::size_t i) {
        if (i >= DISP_ROWS * DISP_COLS) {
            return;
        }
        blocks[i >> 4] |= uint16_t(1u << (i & 15));
    }
    void clear(std::size_t i) {
        blocks[i >> 4] &= uint16_t(~(1u << (i & 15)));
    }
    void assign(std::size_t i, bool v) {
        v ? set(i) : clear(i);
    }
};

class PhysSnow {
public:
    // First, call getLanded and draw each of those flakes. Then call step,
    // then finally getActive and draw them.
    PhysSnow(uint16_t pFlakes);

    void initFlakes(uint8_t pNumFlakes);
    void setGravity(Direction pGraavity);
    void step();

    const Snowflake *getFlakes() const {
        return mFlakes;
    }
    uint16_t flakeCount() const {
        return mFlakeCount;
    }
    void setEnergy(uint8_t pEnergy) {
        mEnergy = pEnergy;
    }

private:
    void doFlakeDirection(Snowflake *pFlake);
    void doFlakeMovement(Snowflake *pFlake);

    const Color565 *mFrameBuf;
    DirectionMap    mDirMap;
    Barriers        mBarriers;
    Snowflake      *mFlakes;
    uint16_t        mFlakeCount;
    Direction       mGravity;
    uint8_t         mEnergy;
    int             mStepCount;
};