#include "gpio_expander.h"
#include <Arduino.h>

bool GpioPin::validOutput() const {
    if (type == GPIO_DEFAULT) {
        return expander == nullptr && number >= 0 && number < 64 && digitalPinCanOutput(number);
    }
    return type == GPIO_EXPANDER && expander && number >= 0 && number <= 255 &&
           expander->isReady() && expander->canOutput(static_cast<uint8_t>(number));
}

bool GpioPin::output(bool initialHigh) const {
    if (!validOutput()) return false;
    if (type == GPIO_EXPANDER) return expander->configureOutput(static_cast<uint8_t>(number), initialHigh);
    pinMode(static_cast<uint8_t>(number), OUTPUT);
    ::digitalWrite(static_cast<uint8_t>(number), initialHigh ? HIGH : LOW);
    return true;
}

bool GpioPin::write(bool high) const {
    if (!validOutput()) return false;
    if (type == GPIO_EXPANDER) return expander->digitalWrite(static_cast<uint8_t>(number), high);
    ::digitalWrite(static_cast<uint8_t>(number), high ? HIGH : LOW);
    return true;
}
