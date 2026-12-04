#pragma once

#include <stdint.h>

// The sketch owns the expander and initializes its bus before giving it to a user.
// Implementations must serialize updates and preserve all other output bits.
class GpioExpander {
public:
    virtual ~GpioExpander() = default;
    virtual bool isReady() const = 0;
    virtual bool canOutput(uint8_t pin) const = 0;
    virtual bool configureOutput(uint8_t pin, bool initialHigh) = 0;
    virtual bool digitalWrite(uint8_t pin, bool high) = 0;
};

enum GpioType : uint8_t { GPIO_DEFAULT, GPIO_EXPANDER };

// A physical output, not a pin number to pass to third-party GPIO-only drivers.
// All levels are electrical levels: true=HIGH, false=LOW (no implicit inversion).
struct GpioPin {
    GpioType type = GPIO_DEFAULT;
    int16_t number = -1;
    GpioExpander *expander = nullptr; // borrowed; must outlive every user

    static GpioPin gpio(int16_t pin) { return {GPIO_DEFAULT, pin, nullptr}; }
    static GpioPin expanded(GpioExpander &device, uint8_t pin) { return {GPIO_EXPANDER, pin, &device}; }

    bool validOutput() const;
    bool output(bool initialHigh) const;
    bool write(bool high) const;
};
