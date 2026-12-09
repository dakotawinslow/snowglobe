#include "PhysSnow.h"

PhysSnow::PhysSnow(uint16_t pFlakes) {
    mFlakeCount = pFlakes;
    mFlakes     = new Snowflake[mFlakeCount];
    for (int i = 0; i < pFlakes; i++) {
        mFlakes[i].color     = C_WHITE;
        mFlakes[i].direction = E;
        mFlakes[i].inertia   = 0;
        mFlakes[i].landed    = false;
        mFlakes[i].point     = {static_cast<uint8_t>((rand32() >> 25) + 56),
                                static_cast<uint8_t>((rand32() >> 25) + 56)};
        // printf("Init to %d\n", mFlakes[i].point.toIndex());
    }
    mGravity = S;
    mEnergy  = 255;
    std::fill_n(mBarriers.blocks, BARRIERGRID_LEN, 0xFFFF);
    for (int row = 0; row < DISP_ROWS; row++) {
        int start = screen_circle.lines[row].start;
        int end   = screen_circle.lines[row].end - 2;
        for (int bit = start; bit < end; bit++) {
            mBarriers.clear(bit);
        }
    }
    for (int cell = 0; cell < VECTORGRID_LEN; cell++) {
        mDirMap.cells[cell].direction = static_cast<Direction>(rand32() >> 29);
        mDirMap.cells[cell].theshold  = rand32() >> 24;
    }
}

void PhysSnow::step() {
    /*
    We start by updating the vector map. Energy starts at 255,
    and each timestep, it decays. The vector direction of any cell with
    threshold > energy is set to mGravity.

    For each particle of snow, we:
    0. skip if landed
    1. Check if we have landed on the floor or other snow
        - landed means there is a "floor" pixel right below us
    (gravity-dependant)
        - if so, set landed = true
    2. Decide if we will change our direction, flat dice
        a. If we do, decide whether to follow the cell's vector (energy-based)
            - look up the cell's vector and apply it to us
        b. if not, choose a random direction!
            - apply it to us
    3. Decide how much to move (0-3 spaces)
        rand(0,1) - inertia (0, 1, 2)
        check the destination, move if we can

    */
    for (int i = 0; i < VECTORGRID_LEN; i++)
        if (mDirMap.cells[i].theshold > mEnergy) {
            if (mDirMap.cells[i].direction != mGravity) {
                // printf("Cell %d has fallen to gravity.\n", i);
                mDirMap.cells[i].direction = mGravity;
            }
        }
    for (int i = 0; i < mFlakeCount; i++) {
        Snowflake *flake = &mFlakes[i];
        if (flake->landed) {
            continue;
        }
        // printf("B: Trying to get %d\n", flake->point.toIndex() +
        // dirToOffset(mGravity));
        if (mBarriers.get(flake->point.toIndex() + dirToNeighbors(mGravity))) {
            flake->landed = true;
            // check if we should slump
            if (rand32() >> 31) {
                if (mBarriers.get(flake->point.toIndex() +
                                  dirToNeighbors(mGravity) - 1)) {
                    flake->point = Point::fromIndex(
                        flake->point.toIndex() + dirToNeighbors(mGravity) - 1);
                }
            } else

                mBarriers.set(flake->point.toIndex());
            // mBarriers.set(flake->point.toIndex() + dirToOffset(E));
            // mBarriers.set(flake->point.toIndex() + dirToOffset(S));
            // mBarriers.set(flake->point.toIndex() + dirToOffset(SE));
            continue;
        }
        doFlakeDirection(flake);
        doFlakeMovement(flake);
    }
    if (mStepCount % 5 == 0 && mEnergy != 0) {
        mEnergy--;
        // printf("energy: %d\n", mEnergy);
    }
    mStepCount++;
}

void PhysSnow::doFlakeDirection(Snowflake *pFlake) {
    // 2. Decide if we will change our direction, flat dice
    // a. If we do, decide whether to follow the cell's vector (energy-based)
    //     - look up the cell's vector and apply it to us
    // b. if not, choose a random direction!
    //     - apply it to us
    if (rand32() >> 29 != 0) { // 1-in-16 chance of direction change
        return;
    }
    if (!(rand32() >> 24 < mEnergy)) {
        pFlake->direction =
            mDirMap.getVecFromScreen(pFlake->point.x, pFlake->point.y)
                .direction;
    } else {
        pFlake->direction = static_cast<Direction>(rand32() >> 29);
    }
}
void PhysSnow::doFlakeMovement(Snowflake *pFlake) {
    /*
    3. Decide how much to move (0-3 spaces)
       rand(0,1) + inertia (0, 1, 2)
    check the destination, move if we can
    */
    int distance = (rand32() >> 31) + pFlake->inertia;
    // printf("distance: %d\n", distance);
    int stepOff  = dirToNeighbors(pFlake->direction);
    // printf("stepOff: %d\n", stepOff);
    for (int i = distance; i > 0; i--) {
        // printf("A: trying to get %d\n", pFlake->point.toIndex() + (stepOff *
        // i));
        if (!mBarriers.get(pFlake->point.toIndex() + (stepOff * i))) {
            // printf("Old Loc %d\n", pFlake->point.toIndex());
            pFlake->point =
                Point::fromIndex(pFlake->point.toIndex() + (stepOff * i));
            // printf(" New Loc %d\n", pFlake->point.toIndex());
            return;
        }
    }
}

void PhysSnow::setGravity(Direction pGravity) {
    mGravity = pGravity;
    if (mEnergy < 220)
        mEnergy += 30;
    std::fill_n(mBarriers.blocks, BARRIERGRID_LEN, 0xFFFF);
    for (int row = 0; row < DISP_ROWS; row++) {
        int start = screen_circle.lines[row].start;
        int end   = screen_circle.lines[row].end - 2;
        for (int bit = start; bit < end; bit++) {
            mBarriers.clear(bit);
        }
    }
    for (int cell = 0; cell < VECTORGRID_LEN; cell++) {
        mDirMap.cells[cell].direction = static_cast<Direction>(rand32() >> 29);
        mDirMap.cells[cell].theshold  = rand32() >> 24;
    }
    for (int i = 0; i < mFlakeCount; i++) {
        mFlakes[i].landed = false;
    }
}