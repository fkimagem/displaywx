#pragma once

#include "gpio_expander.h"
#include <Wire.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <atomic>

// Output driver: 0..7 = IO0..IO7, 8..11 = OC0..OC3 (push-pull).
// CH422G direction is shared by IO0..7. This driver keeps that bank in OUTPUT.
// No board pins, reset sequence, PWM or I2C address are inferred here.
class CH422GExpander : public GpioExpander {
public:
    CH422GExpander() = default;
    ~CH422GExpander() override;
    CH422GExpander(const CH422GExpander &) = delete;
    CH422GExpander &operator=(const CH422GExpander &) = delete;

    // Setup only. beginOnBus reuses an already initialized TwoWire unchanged.
    // initialOutputs: bit n is the initial level of output n. Default: all HIGH.
    bool begin(TwoWire &wire, int sda, int scl, uint32_t frequencyHz = 400000, uint16_t initialOutputs = 0x0FFF);
    bool beginOnBus(TwoWire &wire, uint16_t initialOutputs = 0x0FFF);
    bool isReady() const override { return m_ready.load(); }
    bool canOutput(uint8_t pin) const override { return pin < 12; }
    bool configureOutput(uint8_t pin, bool initialHigh) override;
    bool digitalWrite(uint8_t pin, bool high) override;

private:
    bool writeRegister(uint8_t command, uint8_t value);
    TwoWire *m_wire = nullptr;
    SemaphoreHandle_t m_mutex = nullptr;
    uint16_t m_outputs = 0x0FFF;
    std::atomic<bool> m_ready{false};
};
