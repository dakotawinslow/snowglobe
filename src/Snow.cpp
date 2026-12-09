#include "src/Snow.h"

Snow::Snow() {
    // TODO: implement me
}

Snow::~Snow() {
    // TODO: implement me
}

void Snow::init() {
    for (int i = 0; i < NUM_FLAKES; i++) {
        bool placed = false;
        while (!placed) {
            mFlakes[i].point.x = (uint8_t)((rand32() >> 8) % SNOW_COLS);
            mFlakes[i].point.y = (uint8_t)((rand32() >> 8) % SNOW_ROWS);
            placed             = !mColGrid.get(mFlakes[i].point.x, mFlakes[i].point.y);
        }
        mFlakes[i].thresh = (uint8_t)(rand32() >> 9);
    }
    std::sort(mFlakes, mFlakes + NUM_FLAKES, Snowflake::comp_thr);
    mEnergy  = 0xFF;
    mGravity = S;
}

void Snow::step() {
    uint16_t rand  = (uint16_t)(rand32() >> 8);
    int      i     = 0;
    int      speed = (mEnergy >> 5) + 1;
    for (; mFlakes[i].thresh < mEnergy && i < NUM_FLAKES; i++) {
        doHighEnergy(i, speed);
    }
    for (; i < NUM_FLAKES; i++) {
        doLowEnergy(i);
    }
    if (mEnergy && !(rand >> 14)) {
        mEnergy -= 1;
    }
}

void Snow::doHighEnergy(int pIdx, int pSpeed) {
    uint32_t rand = rand32();
    if ((rand >> 28) > pSpeed) {
        return;
    }
    if (rand >> 30 == 0) {
        mFlakes[pIdx].dir = (Direction)((rand >> 8) & 0x07);
    }
    // Direction dir = (Direction)((rand32() >> 8) & 0x07);
    Neighbor n = dirToNeighbors(mFlakes[pIdx].dir);
    if (!mColGrid.get(mFlakes[pIdx].point.x + n.down.x,
                      mFlakes[pIdx].point.y + n.down.y)) {
        mFlakes[pIdx].point.x += n.down.x;
        mFlakes[pIdx].point.y += n.down.y;
    }
}

void Snow::doLowEnergy(int pIdx) {
    uint32_t rand = rand32();
    if (rand & 3) {
        return;
    }
    Neighbor n = dirToNeighbors(mGravity);
    mColGrid.put(mFlakes[pIdx].point.x, mFlakes[pIdx].point.y, 0);
    if (!mColGrid.get(mFlakes[pIdx].point.x + n.down.x, mFlakes[pIdx].point.y + n.down.y)) {
        mFlakes[pIdx].point.x += n.down.x;
        mFlakes[pIdx].point.y += n.down.y;
    } else if (!mColGrid.get(mFlakes[pIdx].point.x + n.left.x, mFlakes[pIdx].point.y + n.left.y)) {
        mFlakes[pIdx].point.x += n.left.x;
        mFlakes[pIdx].point.y += n.left.y;
    } else if (!mColGrid.get(mFlakes[pIdx].point.x + n.right.x, mFlakes[pIdx].point.y + n.right.y)) {
        mFlakes[pIdx].point.x += n.right.x;
        mFlakes[pIdx].point.y += n.right.y;
    }
    mColGrid.put(mFlakes[pIdx].point.x, mFlakes[pIdx].point.y, 1);
}