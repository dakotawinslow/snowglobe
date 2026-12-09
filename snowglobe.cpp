#include "assets/spritearrays.h"
#include "hardware/gpio.h"
#include "hardware/i2c.h"
#include "hardware/pio.h"
#include "hardware/pwm.h"
#include "hardware/sync.h"
#include "hello.pio.h"
#include "pico/stdlib.h"
#include "src/Buttons.h"
#include "src/Display.h"
#include "src/Draw.h"
#include "src/GraphicTypes.h"
#include "src/Leds.h"
#include "src/Snow.h"
#include "src/SnowGame.h"
#include "src/Stk8328c.h"
#include "src/config.h"
#include <cstdint>
#include <pico/low_power.h>
#include <pico/time.h>
#include <pico/types.h>
#include <stdio.h>
#include <sys/cdefs.h>

#define FRAMERATE   60
#define TICK_MICROS ((1000 * 1000 / FRAMERATE))

#define HELLO_PIO_LED_PIN PIN_DEBUG_0

static volatile bool game_tick;

bool gameTickCallback(__unused struct repeating_timer *t) {
    ::game_tick = true;
    // set event flag
    __sev();
    return true;
}

void napTime() {
    gpio_init(PIN_BUTTON_D);    // input by default
    gpio_pull_up(PIN_BUTTON_D); // assumes the button pulls to ground
    sleep_ms(1);
    int rc = low_power_pstate_until_gpio_pin_state(
        PIN_BUTTON_D, true, false, // edge, falling
        NULL,                      // default Pstate
        NULL);
}

static struct repeating_timer tickTimer;
static uint32_t               frameNum = 0;
static Display                display;
static Stk8328c               accel;
static Stk8328c::Accel        accelVec;
static Direction              gravity     = S;
static uint                   gravTimeout = 0;
static DisplayParams          dispParams;
static Draw                   draw;
static uint16_t              *fb[2];
static bool                   workingBuf = 0;
static SnowGame               snowgame;
static BaseGame              *game = &snowgame;
static PanelLEDs              leds(PIN_LED0, PIN_LED1, PIN_LED2, PIN_LED3);
static uint                   sleepTimeout = SLEEP_TIMEOUT;
static Buttons                buttons;

static uint16_t fb0[DISP_ROWS * DISP_COLS];
static uint16_t fb1[DISP_ROWS * DISP_COLS];

int main() {

    fb[0] = fb0;
    fb[1] = fb1;

    stdio_init_all();

    leds.init();
    buttons.init();

    // sleep_ms(2000);

    PIO  pio;
    uint sm;
    uint offset;

    bool success = pio_claim_free_sm_and_add_program_for_gpio_range(&hello_program, &pio, &sm, &offset, HELLO_PIO_LED_PIN, 1, true);
    hard_assert(success);
    hello_program_init(pio, sm, offset, HELLO_PIO_LED_PIN);

    printf("Init accel...\n");
    accel.begin(ACCEL_I2C_BUS, ACCEL_ADDR, PIN_ACCEL_SDA, PIN_ACCEL_SCL);
    accel.clearShakeInterrupt();
    accel.setPowerMode(Stk8328c::PowerMode::Normal);
    accel.setRange(Stk8328c::Range::G4);
    accel.read(accelVec);
    printf("Accel init valaues: x %f, y %f, z %f\n", accelVec.x, accelVec.y, accelVec.z);

    printf("Init display...\n");
    dispParams.baudrate = SPI_DISP_BAUD;
    dispParams.sdaPin   = PIN_DISP_MOSI;
    dispParams.clkPin   = PIN_DISP_SCK;
    dispParams.csPin    = PIN_DISP_CS;
    dispParams.dcPin    = PIN_DISP_DC;
    dispParams.rstPin   = PIN_DISP_RST;
    dispParams.spiBus   = SPI_DISP_PORT;
    dispParams.screenh  = DISP_ROWS;
    dispParams.screenw  = DISP_COLS;
    dispParams.pwrPin   = PIN_DISP_PWR;

#ifdef SCREEN_DIMMING
    display.setPwrLevel(0x8A00);
#endif

    display.init(&dispParams);

    printf("Init timer...\n");
    add_repeating_timer_us(TICK_MICROS, gameTickCallback, NULL, &tickTimer);

    draw.setBuf(fb[workingBuf]);

    printf("Init snowgame...\n");
    game->init(&draw, &leds, &buttons, &accel);

    while (1) {
        while (!game_tick) {
            __wfe();
        }
        display.writeFB(fb[workingBuf], DISP_COLS * DISP_ROWS);
        game_tick = false;

        frameNum += 1;

        workingBuf = !workingBuf;
        draw.setBuf(fb[workingBuf]);

        buttons.update();
        printf("L: %b, U: %b, D: %b, R: %b\n", buttons.held(BTN_L), buttons.held(BTN_U), buttons.held(BTN_D), buttons.held(BTN_R));

        game->step();

        if (game->inactive()) {
            sleepTimeout--;
        } else {
            sleepTimeout = SLEEP_TIMEOUT;
        }
        if (!sleepTimeout) {
            accel.enableShakeInterrupt(100);
            accel.setPowerMode(Stk8328c::PowerMode::LowPower);
            gpio_init(PIN_ACCEL_INT1);
            powman_enable_gpio_wakeup(1, PIN_ACCEL_INT1, false, true);

            display.off();

            napTime();
        }

        display.wait();
        if (game_tick) {
            printf("Tick hit before DMA finished. Sad day.\n");
        }
    }
}
