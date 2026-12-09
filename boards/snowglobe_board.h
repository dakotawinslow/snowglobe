// Board definition for snowglobe (RP2350, 4MB QSPI flash)

#ifndef _BOARDS_SNOWGLOBE_H
#define _BOARDS_SNOWGLOBE_H

// For board detection
#define SNOWGLOBE_BOARD

// --- RP2350 platform ---
// pico_cmake_set PICO_PLATFORM=rp2350

// --- Flash ---
// pico_cmake_set_default PICO_FLASH_SIZE_BYTES = (4 * 1024 * 1024)
#ifndef PICO_FLASH_SIZE_BYTES
#define PICO_FLASH_SIZE_BYTES (4 * 1024 * 1024)
#endif

// --- Clocks ---
// Standard RP2350 system clock: 150 MHz
#ifndef SYS_CLK_HZ
#define SYS_CLK_HZ 150000000
#endif

// Pins
#define SPI_DISP_PORT spi1
#define SPI_DISP_BAUD (75 * 1000 * 1000)
#define PIN_DISP_CS   9
#define PIN_DISP_SCK  10
#define PIN_DISP_MOSI 11
#define PIN_DISP_DC   7
#define PIN_DISP_RST  8
#define PIN_DISP_PWR  26

#define DISP_ROWS    240
#define DISP_COLS    240
#define DISP_BUF_LEN (2 * DISP_ROWS * DISP_COLS)

#define ACCEL_ADDR     0x1F
#define ACCEL_I2C_BUS  i2c0
#define PIN_ACCEL_SDA  12
#define PIN_ACCEL_SCL  13
#define PIN_ACCEL_INT1 14
#define PIN_ACCEL_INT2 15
#define ACCEL_X_INV    1
#define ACCEL_Y_INV    -1
#define ACCEL_Z_INV    0
#define ACCEL_SWAP_XY

#define PIN_LED0 22
#define PIN_LED1 23
#define PIN_LED2 24
#define PIN_LED3 25

#define PIN_BATT_MEAS    27
#define ADC_CH_BATT_MEAS 0

#define PIN_DEBUG_0 0
#define PIN_DEBUG_1 1
#define PIN_DEBUG_2 2
#define PIN_DEBUG_3 3

#define PIN_BUTTON_L 16
#define PIN_BUTTON_U 17
#define PIN_BUTTON_D 18
#define PIN_BUTTON_R 19

#endif
