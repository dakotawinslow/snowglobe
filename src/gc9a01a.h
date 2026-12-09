// gc9a01a.h  --  minimal GC9A01A command builders for the cheap round SPI
// modules, header-only, no dependencies.
//
// Scope: what a typical 240x240 round module (SCL, SDA, DC, CS, RES pins; no
// MISO, no TE, backlight hard-wired) can actually use. This mirrors what the
// Adafruit GC9A01A driver exposes: init table, rotation (MADCTL), inversion,
// address window + memory write, display on/off, sleep.
//
// Every function writes one complete command into pData:
//
//     pData[0]      = opcode            -> send with D/C LOW
//     pData[1..N]   = parameter bytes   -> send with D/C HIGH (N = suffix of
//                                          the function name)
//
// and returns the total byte count (1 + N). Multi-byte values are written high
// byte first. Bit-field arguments are masked to their field width.
//
// pData must hold at least MAX_COMMAND_SIZE bytes (raw_command_n excepted).
//
// Memory write (2Ch) only builds the opcode; stream the pixel bytes yourself
// with D/C HIGH.
//
// Deliberately omitted (useless on these modules, or pointless to build at
// runtime):
//   - all read commands (no MISO)
//   - tearing effect, RGB/VSYNC interface, 2-data-line SPI
//   - brightness / CTRL display (51h, 53h): backlight is not driven by the chip
//   - partial mode, idle (8-colour) mode, vertical scrolling
//   - power control, charge pump, frame rate, gamma, display function control
//     builders: these are only written once at init, so they live as raw bytes
//     in kInitTable below instead.
//
// Data sheet: GC9A01A Rev 1.0.

#pragma once
#include <stdint.h>

namespace gc9a01 {

constexpr uint8_t MAX_COMMAND_SIZE =
    5; // largest builder: 1 + 4 parameter bytes

// ---- Opcodes ---------------------------------------------------------------
enum Opcode : uint8_t {
    OP_ENTER_SLEEP_MODE         = 0x10,
    OP_SLEEP_OUT                = 0x11,
    OP_DISPLAY_INVERSION_OFF    = 0x20,
    OP_DISPLAY_INVERSION_ON     = 0x21,
    OP_DISPLAY_OFF              = 0x28,
    OP_DISPLAY_ON               = 0x29,
    OP_COLUMN_ADDRESS_SET       = 0x2A,
    OP_ROW_ADDRESS_SET          = 0x2B,
    OP_MEMORY_WRITE             = 0x2C,
    OP_MEMORY_ACCESS_CONTROL    = 0x36,
    OP_PIXEL_FORMAT_SET         = 0x3A,
    // Used only by kInitTable:
    OP_DISPLAY_FUNCTION_CONTROL = 0xB6,
    OP_POWER_CONTROL_2          = 0xC3,
    OP_POWER_CONTROL_3          = 0xC4,
    OP_POWER_CONTROL_4          = 0xC9,
    OP_FRAME_RATE               = 0xE8,
    OP_INTER_REGISTER_ENABLE_2  = 0xEF,
    OP_SET_GAMMA1               = 0xF0,
    OP_SET_GAMMA2               = 0xF1,
    OP_SET_GAMMA3               = 0xF2,
    OP_SET_GAMMA4               = 0xF3,
    OP_INTER_REGISTER_ENABLE_1  = 0xFE,
};

// COLMOD (3Ah) pixel-format code for the SPI side. 16-bit RGB565 is what
// kInitTable selects and what you want.
constexpr uint8_t PIXEL_FORMAT_16BIT = 0x5;

namespace detail {

inline uint8_t build0(uint8_t *p, uint8_t op) {
    p[0] = op;
    return 1;
}
inline uint8_t build1(uint8_t *p, uint8_t op, uint8_t a) {
    p[0] = op;
    p[1] = a;
    return 2;
}
// Two 16-bit values -> 4 parameter bytes, each high byte first.
inline uint8_t build_u16_u16(uint8_t *p, uint8_t op, uint16_t a, uint16_t b) {
    p[0] = op;
    p[1] = (uint8_t)(a >> 8);
    p[2] = (uint8_t)a;
    p[3] = (uint8_t)(b >> 8);
    p[4] = (uint8_t)b;
    return 5;
}

} // namespace detail

// ---- Power / display state -------------------------------------------------

inline uint8_t enter_sleep_mode_0(uint8_t *pData) {
    return detail::build0(pData, OP_ENTER_SLEEP_MODE);
} // 10h  (wait ~5 ms before next cmd, 120 ms before Sleep Out)
inline uint8_t sleep_out_0(uint8_t *pData) {
    return detail::build0(pData, OP_SLEEP_OUT);
} // 11h  (wait ~120 ms afterwards)
inline uint8_t display_inversion_off_0(uint8_t *pData) {
    return detail::build0(pData, OP_DISPLAY_INVERSION_OFF);
} // 20h
inline uint8_t display_inversion_on_0(uint8_t *pData) {
    return detail::build0(pData, OP_DISPLAY_INVERSION_ON);
} // 21h  (these modules need this for correct colours; kInitTable sends it)
inline uint8_t display_off_0(uint8_t *pData) {
    return detail::build0(pData, OP_DISPLAY_OFF);
} // 28h
inline uint8_t display_on_0(uint8_t *pData) {
    return detail::build0(pData, OP_DISPLAY_ON);
} // 29h

// ---- Drawing window and pixel data -----------------------------------------

// 2Ah: column window. Both values 0..239; pStartColumn <= pEndColumn.
inline uint8_t column_address_set_4(uint8_t *pData, uint16_t pStartColumn,
                                    uint16_t pEndColumn) {
    return detail::build_u16_u16(pData, OP_COLUMN_ADDRESS_SET, pStartColumn,
                                 pEndColumn);
}

// 2Bh: row window.
inline uint8_t row_address_set_4(uint8_t *pData, uint16_t pStartRow,
                                 uint16_t pEndRow) {
    return detail::build_u16_u16(pData, OP_ROW_ADDRESS_SET, pStartRow, pEndRow);
}

// 2Ch: opcode only. Follow it with RGB565 pixel bytes (D/C HIGH, high byte
// first) until any other command.
inline uint8_t memory_write_0(uint8_t *pData) {
    return detail::build0(pData, OP_MEMORY_WRITE);
}

// ---- Rotation / colour order -----------------------------------------------

// 36h. Flags are 0/1: pMY row order, pMX column order, pMV row/column exchange
// (these three give the 8 rotations/mirrors), pBGR 0 = RGB, 1 = BGR.
inline uint8_t memory_access_control_1(uint8_t *pData, uint8_t pMY, uint8_t pMX,
                                       uint8_t pMV, uint8_t pBGR) {
    return detail::build1(pData, OP_MEMORY_ACCESS_CONTROL,
                          (uint8_t)(((pMY & 1) << 7) | ((pMX & 1) << 6) |
                                    ((pMV & 1) << 5) | ((pBGR & 1) << 3)));
}

// 3Ah. pDbi = SPI pixel format; use PIXEL_FORMAT_16BIT. (The RGB-interface
// nibble is always written as the same value; it is ignored over SPI.)
inline uint8_t pixel_format_set_1(uint8_t *pData, uint8_t pDbi) {
    return detail::build1(pData, OP_PIXEL_FORMAT_SET,
                          (uint8_t)(((pDbi & 0x07) << 4) | (pDbi & 0x07)));
}

// ---- Escape hatch ----------------------------------------------------------

// Build any command from raw bytes. Writes 1 + pCount bytes and returns that.
// pParams may be nullptr when pCount is 0.
inline uint8_t raw_command_n(uint8_t *pData, uint8_t pCommand,
                             const uint8_t *pParams, uint8_t pCount) {
    pData[0] = pCommand;
    for (uint8_t i = 0; i < pCount; ++i)
        pData[1 + i] = pParams[i];
    return (uint8_t)(1 + pCount);
}

// ---- Init sequence (same as the Adafruit driver) ---------------------------

constexpr uint16_t INIT_DELAY_MS =
    150; // Adafruit uses 150 ms after Sleep Out and Display On

static const uint8_t kInitTable[] = {
    OP_INTER_REGISTER_ENABLE_2,
    0,
    0xEB,
    1,
    0x14,
    OP_INTER_REGISTER_ENABLE_1,
    0,
    OP_INTER_REGISTER_ENABLE_2,
    0,
    0xEB,
    1,
    0x14,
    0x84,
    1,
    0x40,
    0x85,
    1,
    0xFF,
    0x86,
    1,
    0xFF,
    0x87,
    1,
    0xFF,
    0x88,
    1,
    0x0A,
    0x89,
    1,
    0x21,
    0x8A,
    1,
    0x00,
    0x8B,
    1,
    0x80,
    0x8C,
    1,
    0x01,
    0x8D,
    1,
    0x01,
    0x8E,
    1,
    0xFF,
    0x8F,
    1,
    0xFF,
    OP_DISPLAY_FUNCTION_CONTROL,
    2,
    0x00,
    0x00,
    OP_MEMORY_ACCESS_CONTROL,
    1,
    0x48, // MX | BGR
    OP_PIXEL_FORMAT_SET,
    1,
    0x05, // 16 bits/pixel
    0x90,
    4,
    0x08,
    0x08,
    0x08,
    0x08,
    0xBD,
    1,
    0x06,
    0xBC,
    1,
    0x00,
    0xFF,
    3,
    0x60,
    0x01,
    0x04,
    OP_POWER_CONTROL_2,
    1,
    0x13,
    OP_POWER_CONTROL_3,
    1,
    0x13,
    OP_POWER_CONTROL_4,
    1,
    0x22,
    0xBE,
    1,
    0x11,
    0xE1,
    2,
    0x10,
    0x0E,
    0xDF,
    3,
    0x21,
    0x0C,
    0x02,
    OP_SET_GAMMA1,
    6,
    0x45,
    0x09,
    0x08,
    0x08,
    0x26,
    0x2A,
    OP_SET_GAMMA2,
    6,
    0x43,
    0x70,
    0x72,
    0x36,
    0x37,
    0x6F,
    OP_SET_GAMMA3,
    6,
    0x45,
    0x09,
    0x08,
    0x08,
    0x26,
    0x2A,
    OP_SET_GAMMA4,
    6,
    0x43,
    0x70,
    0x72,
    0x36,
    0x37,
    0x6F,
    0xED,
    2,
    0x1B,
    0x0B,
    0xAE,
    1,
    0x77,
    0xCD,
    1,
    0x63,
    OP_FRAME_RATE,
    1,
    0x34,
    0x62,
    12,
    0x18,
    0x0D,
    0x71,
    0xED,
    0x70,
    0x70,
    0x18,
    0x0F,
    0x71,
    0xEF,
    0x70,
    0x70,
    0x63,
    12,
    0x18,
    0x11,
    0x71,
    0xF1,
    0x70,
    0x70,
    0x18,
    0x13,
    0x71,
    0xF3,
    0x70,
    0x70,
    0x64,
    7,
    0x28,
    0x29,
    0xF1,
    0x01,
    0xF1,
    0x00,
    0x07,
    0x66,
    10,
    0x3C,
    0x00,
    0xCD,
    0x67,
    0x45,
    0x45,
    0x10,
    0x00,
    0x00,
    0x00,
    0x67,
    10,
    0x00,
    0x3C,
    0x00,
    0x00,
    0x00,
    0x01,
    0x54,
    0x10,
    0x32,
    0x98,
    0x74,
    7,
    0x10,
    0x85,
    0x80,
    0x00,
    0x00,
    0x4E,
    0x00,
    0x98,
    2,
    0x3E,
    0x07,
    OP_DISPLAY_INVERSION_ON,
    0,
    OP_SLEEP_OUT,
    0x80, // then wait INIT_DELAY_MS
    OP_DISPLAY_ON,
    0x80, // then wait INIT_DELAY_MS
    0x00  // end of table
};

// Fetch the next command from the table, formatted exactly like the
// gc9a01a_cmd.h builders:
//   pData[0] = opcode (send D/C low), pData[1..] = parameters (send D/C high).
// pLen receives the total byte count, pDelayMs how long to wait after sending
// (0 = none). pCursor must start at kInitTable. Returns false when the table is
// finished. pData needs room for 1 + 12 bytes.
inline bool next_init_command(const uint8_t *&pCursor, uint8_t *pData,
                              uint8_t &pLen, uint16_t &pDelayMs) {
    uint8_t cmd = *pCursor++;
    if (cmd == 0x00)
        return false;
    uint8_t flags = *pCursor++;
    uint8_t count = flags & 0x7F;
    pData[0]      = cmd;
    for (uint8_t i = 0; i < count; ++i)
        pData[1 + i] = *pCursor++;
    pLen     = (uint8_t)(1 + count);
    pDelayMs = (flags & 0x80) ? INIT_DELAY_MS : 0;
    return true;
}

} // namespace gc9a01