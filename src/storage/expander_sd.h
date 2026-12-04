#pragma once

#include "../io/gpio_expander.h"
#include <FS.h>
#include <SPI.h>

namespace displaywx { namespace storage {
// Internal single-session backend. FatFs controls CS through GpioPin at each
// selection/deselection, inside the same SPI transaction lock as the transfer.
fs::FS *beginExpanderSD(const GpioPin &cs, SPIClass &spi, uint32_t frequencyHz, uint8_t maxFiles);
bool endExpanderSD();
} }
