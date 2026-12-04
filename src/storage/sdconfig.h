#pragma once

#include "sdpolicy.h"
#include "../io/gpio_expander.h"
#include <SPI.h>

// SPI and expander belong to the sketch and must outlive the mounted session.
struct SDConfig {
    int8_t cs = -1;
    int8_t sck = -1;
    int8_t miso = -1;
    int8_t mosi = -1;
    SPIClass *spi = &SPI;
    uint32_t frequencyHz = displaywx::storage::kSdDefaultFrequencyHz;
    bool initializeSPI = true;
    GpioType csType = GPIO_DEFAULT;
    GpioExpander *expander = nullptr;

    GpioPin chipSelect() const { return {csType, cs, expander}; }
};
