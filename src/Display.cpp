#include "src/Display.h"
#include "src/gc9a01a.h"
#include <hardware/dma.h>
#ifdef SCREEN_DIMMING
#include <hardware/clocks.h>
#include <hardware/pwm.h>
#endif
#include <hardware/spi.h>

Display::Display() {
}

void Display::init(DisplayParams *pParams) {
    mParams = pParams;

    // SPI init

    if (spi_init(mParams->spiBus, mParams->baudrate) <= 0) {
        printf("Alas! SPI init has failed us! Stalling...\n");
        while (1) {
            sleep_ms(1);
        }
    }

    // Power switch: set the level before enabling the output so it starts off
    gpio_init(mParams->pwrPin);
    gpio_put(mParams->pwrPin, 1);
    gpio_set_dir(mParams->pwrPin, GPIO_OUT);

    // DMA Init
    mDMA = dma_claim_unused_channel(true);

    on();
}

void Display::on() {
    if (mOn) {
        return;
    }

    uint8_t        data[13];
    const uint8_t *cursor = gc9a01::kInitTable;
    uint8_t        len;
    uint16_t       delayMs;

    gpio_init(mParams->dcPin);
    gpio_init(mParams->rstPin);
    gpio_init(mParams->csPin);
    gpio_set_dir(mParams->dcPin, GPIO_OUT);
    gpio_set_dir(mParams->rstPin, GPIO_OUT);
    gpio_set_dir(mParams->csPin, GPIO_OUT);

    // Apply power while the panel is held in reset
    gpio_put(mParams->rstPin, 0);
#ifdef SCREEN_DIMMING
    applyPwrLevel(); // power up and run init at the requested level
#else
    gpio_put(mParams->pwrPin, 0);
#endif
    gpio_set_function(mParams->sdaPin, GPIO_FUNC_SPI);
    gpio_set_function(mParams->clkPin, GPIO_FUNC_SPI);
    sleep_ms(50);
    gpio_put(mParams->rstPin, 1);
    sleep_ms(150);
    gpio_put(mParams->csPin, 0);

    // GC9A01a Init

    while (gc9a01::next_init_command(cursor, data, len, delayMs)) {
        sendCommand(data, len);
        if (delayMs) {
            sleep_ms(delayMs);
        }
    }

    mOn = true;
}

void Display::off() {
    if (!mOn) {
        return;
    }

    // Let the DMA drain, then let SPI shift out what is left in its FIFO
    wait();
    while (spi_is_busy(mParams->spiBus)) {
        tight_loop_contents();
    }

    // Drive every signal low so the unpowered panel isn't fed through its IOs
    const uint pins[] = {mParams->sdaPin, mParams->clkPin, mParams->csPin,
                         mParams->dcPin, mParams->rstPin};
    for (uint pin : pins) {
        gpio_init(pin); // back to plain GPIO, output value 0
        gpio_set_dir(pin, GPIO_OUT);
    }

    gpio_put(mParams->pwrPin, 1);
#ifdef SCREEN_DIMMING
    gpio_set_function(mParams->pwrPin, GPIO_FUNC_SIO); // take back from PWM
#endif
    mOn = false;
}

#ifdef SCREEN_DIMMING
void Display::setPwrLevel(uint16_t pPwrLevel) {
    mPwrLevel = pPwrLevel;
    if (mOn) {
        applyPwrLevel();
    }
}

void Display::applyPwrLevel() {
    const uint     slice  = pwm_gpio_to_slice_num(mParams->pwrPin);
    const uint32_t period = clock_get_hz(clk_sys) / kPwrPwmHz; // in counts

    // The P-FET conducts while the pin is low, so the pin's high time (the
    // compare level) is the unpowered part of the period.
    const uint32_t onCounts = period * mPwrLevel / 0xFFFF;

    pwm_set_wrap(slice, period - 1);
    pwm_set_gpio_level(mParams->pwrPin, period - onCounts);
    pwm_set_enabled(slice, true);
    gpio_set_function(mParams->pwrPin, GPIO_FUNC_PWM);
}
#endif

void Display::sendCommand(uint8_t *pData, uint8_t pLen) {
    spi_set_format(mParams->spiBus, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    gpio_put(mParams->dcPin, 0);
    spi_write_blocking(mParams->spiBus, &pData[0], 1);
    if (pLen > 1) {
        gpio_put(mParams->dcPin, 1);
        spi_write_blocking(mParams->spiBus, &pData[1], pLen - 1);
    }
}

void Display::writeFB(uint16_t *pFB, int pLen) {
    sendWriteHeader();
    spi_set_format(mParams->spiBus, 16, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    dma_channel_config c = dma_channel_get_default_config(mDMA);
    channel_config_set_transfer_data_size(&c, DMA_SIZE_16);
    channel_config_set_read_increment(&c, true);
    channel_config_set_write_increment(&c, false);
    channel_config_set_dreq(&c, spi_get_dreq(mParams->spiBus, true));

    gpio_put(mParams->dcPin, 1);

    {
        dma_channel_configure(mDMA, &c, &spi_get_hw(mParams->spiBus)->dr,
                              &pFB[0], pLen,
                              true // Start immediately.
        );
    }
}

void Display::fill(uint16_t *pPixel) {
    sendWriteHeader();
    spi_set_format(mParams->spiBus, 16, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    dma_channel_config c = dma_channel_get_default_config(mDMA);
    channel_config_set_transfer_data_size(&c, DMA_SIZE_16);
    channel_config_set_read_increment(&c, true);
    channel_config_set_ring(&c, false, 1);
    channel_config_set_write_increment(&c, false);
    channel_config_set_dreq(&c, spi_get_dreq(mParams->spiBus, true));

    gpio_put(mParams->dcPin, 1);
    {
        dma_channel_configure(
            mDMA, // Channel to be configured
            &c,   // The configuration we just created
            &spi_get_hw(mParams->spiBus)->dr,      // The initial write address
            pPixel,                                // The initial read address
            (mParams->screenw * mParams->screenh), // Number of transfers; in
                                                   // this case each is 1 byte.
            true                                   // Start immediately.
        );
    }
}

void Display::wait() {
    dma_channel_wait_for_finish_blocking(mDMA);
}

void Display::sendWriteHeader() {
    int     len;
    uint8_t data[13];

    len = gc9a01::column_address_set_4(data, 0, mParams->screenw - 1);
    sendCommand(data, len);

    len = gc9a01::row_address_set_4(data, 0, mParams->screenh - 1);
    sendCommand(data, len);

    len = gc9a01::memory_write_0(data);
    sendCommand(data, len);
}