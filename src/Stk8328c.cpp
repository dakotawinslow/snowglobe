#include "Stk8328c.h"

#include "hardware/gpio.h"
#include "pico/stdlib.h"

namespace {
constexpr uint32_t kTimeoutUs = 20000;

constexpr uint8_t kChipId       = 0x25;
constexpr uint8_t kResetCommand = 0xB6;

constexpr uint8_t kRegChipId = 0x00;
constexpr uint8_t kRegXOut =
    0x02; // XL XM YL YM ZL ZM (burst must start at an LSB)
constexpr uint8_t kRegIntSts1     = 0x09;
constexpr uint8_t kRegRange       = 0x0F;
constexpr uint8_t kRegBandwidth   = 0x10;
constexpr uint8_t kRegPower       = 0x11;
constexpr uint8_t kRegSwReset     = 0x14;
constexpr uint8_t kRegIntEn1      = 0x16; // bits 0..2: slope enable X/Y/Z
constexpr uint8_t kRegIntMap1     = 0x19;
constexpr uint8_t kRegIntCfg1     = 0x20;
constexpr uint8_t kRegIntCfg2     = 0x21;
constexpr uint8_t kRegSlopeDelay  = 0x27;
constexpr uint8_t kRegSlopeThresh = 0x28;
constexpr uint8_t kRegSigMotion2  = 0x2A; // any-motion enable

constexpr uint8_t kPowSuspend  = 0x80;
constexpr uint8_t kPowLowPower = 0x40;

constexpr uint8_t kSlopeAllAxes    = 0x07;
constexpr uint8_t kAnyMotionEnable = 0x04; // SIGMOT2
constexpr uint8_t kAnyMotionToInt1 = 0x04; // INTMAP1; also the INTSTS1 flag bit
constexpr uint8_t kInt1ActiveHighPushPull =
    0x01; // INTCFG1 bits 0..1 (INT1_LV, INT1_OD)
constexpr uint8_t kIntCfg1Int1Mask = 0x03;
constexpr uint8_t kLatchForever    = 0x07; // INTCFG2 latch field
constexpr uint8_t kLatchMask       = 0x0F;
constexpr uint8_t kIntReset        = 0x80; // INTCFG2 command bit

constexpr uint8_t  kRangeCode[] = {0x03, 0x05, 0x08, 0x0C};
constexpr uint32_t kSlopeStepMicroG =
    3906; // at +/-2 g; doubles with each range step
} // namespace

bool Stk8328c::begin(i2c_inst_t *pI2c, uint8_t pAddr, uint pSdaPin,
                     uint pSclPin, uint32_t pBaudHz) {
    mI2c   = pI2c;
    mAddr  = pAddr;
    mRange = Range::G2;

    i2c_init(pI2c, pBaudHz);
    gpio_set_function(pSdaPin, GPIO_FUNC_I2C);
    gpio_set_function(pSclPin, GPIO_FUNC_I2C);
    gpio_pull_up(pSdaPin);
    gpio_pull_up(pSclPin);

    uint8_t id = 0;
    if (!readRegs(kRegChipId, &id, 1) || (id != kChipId)) {
        return false;
    }
    if (!writeReg(kRegSwReset, kResetCommand)) {
        return false;
    }
    sleep_ms(5); // datasheet gives no figure; conservative
    return true;
}

bool Stk8328c::readRaw(int16_t pXyz[3]) {
    uint8_t b[6];
    if (!readRegs(kRegXOut, b, 6)) {
        return false;
    }
    for (int i = 0; i < 3; i++) {
        pXyz[i] = static_cast<int16_t>((b[2 * i + 1] << 8) | b[2 * i]);
    }
    return true;
}

bool Stk8328c::read(Accel &pAccel) {
    int16_t raw[3];
    if (!readRaw(raw)) {
        return false;
    }
    // 16384 counts/g at +/-2 g, halving with each range step.
    const float scale =
        1.0f / static_cast<float>(16384 >> static_cast<uint8_t>(mRange));
#ifdef ACCEL_SWAP_XY
    pAccel.y = (raw[0] * scale) * (-1 * ACCEL_Y_INV);
    pAccel.x = (raw[1] * scale) * (-1 * ACCEL_X_INV);
    pAccel.z = (raw[2] * scale) * (-1 * ACCEL_Z_INV);
#else
    pAccel.x = (raw[0] * scale) * (-1 * ACCEL_X_INV);
    pAccel.y = (raw[1] * scale) * (-1 * ACCEL_Y_INV);
    pAccel.z = (raw[2] * scale) * (-1 * ACCEL_Z_INV);
#endif

    return true;
}

bool Stk8328c::setRange(Range pRange) {
    if (!modifyRegSuspended(kRegRange, 0x0F,
                            kRangeCode[static_cast<uint8_t>(pRange)])) {
        return false;
    }
    mRange = pRange;
    return true;
}

bool Stk8328c::setBandwidth(Bandwidth pBandwidth) {
    return modifyRegSuspended(kRegBandwidth, 0x1F,
                              static_cast<uint8_t>(pBandwidth));
}

bool Stk8328c::setPowerMode(PowerMode pMode) {
    const uint8_t bits = (pMode == PowerMode::Suspend)    ? kPowSuspend
                         : (pMode == PowerMode::LowPower) ? kPowLowPower
                                                          : 0;
    return modifyReg(kRegPower, kPowSuspend | kPowLowPower, bits);
}

bool Stk8328c::enableShakeInterrupt(uint16_t pThresholdMg) {
    // Slope threshold LSB is 3.906 mg at +/-2 g, doubling per range step.
    const uint32_t stepMicroG = kSlopeStepMicroG
                                << static_cast<uint8_t>(mRange);
    uint32_t       raw        = (pThresholdMg * 1000u + stepMicroG / 2) / stepMicroG;
    if (raw < 1) {
        raw = 1;
    }
    if (raw > 255) {
        raw = 255;
    }

    return writeReg(kRegSlopeThresh, static_cast<uint8_t>(raw)) &&
           modifyReg(kRegSlopeDelay, 0x03,
                     1) // 2 consecutive samples over threshold
           &&
           modifyReg(kRegIntCfg1, kIntCfg1Int1Mask, kInt1ActiveHighPushPull) &&
           modifyReg(kRegIntCfg2, kLatchMask, kLatchForever) &&
           modifyReg(kRegIntMap1, kAnyMotionToInt1, kAnyMotionToInt1) &&
           modifyReg(kRegIntEn1, kSlopeAllAxes, kSlopeAllAxes) &&
           modifyReg(kRegSigMotion2, kAnyMotionEnable, kAnyMotionEnable);
}

bool Stk8328c::disableShakeInterrupt() {
    return modifyReg(kRegSigMotion2, kAnyMotionEnable, 0) &&
           modifyReg(kRegIntEn1, kSlopeAllAxes, 0);
}

bool Stk8328c::shakeDetected() {
    uint8_t sts = 0;
    return readRegs(kRegIntSts1, &sts, 1) && ((sts & kAnyMotionToInt1) != 0);
}

bool Stk8328c::clearShakeInterrupt() {
    return modifyReg(kRegIntCfg2, kIntReset, kIntReset);
}

// -------------------------------------------------------------------------
// Register access
// -------------------------------------------------------------------------

bool Stk8328c::readRegs(uint8_t pReg, uint8_t *pBuf, uint pLen) {
    return (i2c_write_timeout_us(mI2c, mAddr, &pReg, 1, true, kTimeoutUs) ==
            1) &&
           (i2c_read_timeout_us(mI2c, mAddr, pBuf, pLen, false, kTimeoutUs) ==
            static_cast<int>(pLen));
}

bool Stk8328c::writeReg(uint8_t pReg, uint8_t pValue) {
    const uint8_t cmd[2] = {pReg, pValue};
    return i2c_write_timeout_us(mI2c, mAddr, cmd, 2, false, kTimeoutUs) == 2;
}

bool Stk8328c::modifyReg(uint8_t pReg, uint8_t pMask, uint8_t pValue) {
    uint8_t v = 0;
    return readRegs(pReg, &v, 1) &&
           writeReg(pReg, (v & ~pMask) | (pValue & pMask));
}

// Range and bandwidth may only change while the part is in suspend.
bool Stk8328c::modifyRegSuspended(uint8_t pReg, uint8_t pMask, uint8_t pValue) {
    uint8_t power = 0;
    if (!readRegs(kRegPower, &power, 1) ||
        !writeReg(kRegPower, power | kPowSuspend)) {
        return false;
    }
    const bool ok = modifyReg(pReg, pMask, pValue);
    return writeReg(kRegPower, power) && ok; // always restore the previous mode
}
