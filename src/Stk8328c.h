#ifndef STK8328C_H
#define STK8328C_H

#include <cstdint>

#include "hardware/i2c.h"

/**
 * Minimal Sensortek STK8328-C driver for the snowglobe: Pico SDK, I2C only.
 *
 *     Stk8328c accel;
 *     accel.begin(i2c0, ACCEL_ADDR, PIN_ACCEL_SDA, PIN_ACCEL_SCL);
 *     accel.setRange(Stk8328c::Range::G4);          // sensitivity, per game
 * mode Stk8328c::Accel a; accel.read(a);                                //
 * a.x/.y/.z in g
 *
 * Wake on shake:
 *
 *     accel.enableShakeInterrupt(500);              // ~0.5 g, drives INT1
 * (active high) accel.setPowerMode(Stk8328c::PowerMode::LowPower);
 *     // ... sleep; INT1 goes high and stays high on a shake ...
 *     accel.clearShakeInterrupt();                  // release INT1 and re-arm
 *     accel.setPowerMode(Stk8328c::PowerMode::Normal);
 *
 * All methods return true on success, false on a bus error (or a bad
 * argument). Nothing is cached except the range, which read() needs.
 */
class Stk8328c {
public:
    /** Full-scale range; smaller = more sensitive to gentle tilt. */
    enum class Range : uint8_t { G2, G4, G8, G16 };

    /** Output bandwidth; lower = smoother but slower. Value is the BW register
     * code. */
    enum class Bandwidth : uint8_t {
        Hz7_81 = 0x08,
        Hz15_63,
        Hz31_25,
        Hz62_5,
        Hz125,
        Hz250,
        Hz500,
        Hz1000
    };

    /** LowPower is the mode to sit in while waiting for a shake. */
    enum class PowerMode : uint8_t { Normal, LowPower, Suspend };

    struct Accel {
        float x, y, z;
    };

    /** Set up the I2C pins, check the chip ID and soft-reset to datasheet
     * defaults (+/-2 g, 1 kHz). */
    bool begin(i2c_inst_t *pI2c, uint8_t pAddr, uint pSdaPin, uint pSclPin,
               uint32_t pBaudHz = 400000);

    bool read(Accel &pAccel);      // acceleration in g
    bool readRaw(int16_t pXyz[3]); // raw counts

    bool setRange(Range pRange);
    bool setBandwidth(Bandwidth pBandwidth);
    bool setPowerMode(PowerMode pMode);

    /**
     * Raise INT1 (active high, push-pull, latched) when any axis changes by
     * more than pThresholdMg between samples. Works in Normal and LowPower.
     * The threshold is quantized to the current range, so call setRange()
     * first. Re-call after reset or a range change if you want to keep the
     * same threshold in mg.
     */
    bool enableShakeInterrupt(uint16_t pThresholdMg);
    bool disableShakeInterrupt();
    bool shakeDetected();       // reads the status flag
    bool clearShakeInterrupt(); // releases the latched INT1 pin

private:
    bool readRegs(uint8_t pReg, uint8_t *pBuf, uint pLen);
    bool writeReg(uint8_t pReg, uint8_t pValue);
    bool modifyReg(uint8_t pReg, uint8_t pMask, uint8_t pValue);
    bool modifyRegSuspended(uint8_t pReg, uint8_t pMask, uint8_t pValue);

    i2c_inst_t *mI2c   = nullptr;
    uint8_t     mAddr  = 0;
    Range       mRange = Range::G2;
};

#endif // STK8328C_H
