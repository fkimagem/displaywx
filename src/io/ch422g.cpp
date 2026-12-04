#include "ch422g.h"
#include <Arduino.h>

CH422GExpander::~CH422GExpander() {
    if (m_mutex) vSemaphoreDelete(m_mutex);
}

bool CH422GExpander::writeRegister(uint8_t command, uint8_t value) {
    m_wire->beginTransmission(command);
    const bool written = m_wire->write(value) == 1;
    const uint8_t error = m_wire->endTransmission();
    if (!written || error) Serial.printf("CH422G: command 0x%02X failed (I2C %u)\n", command, error);
    return written && error == 0;
}

bool CH422GExpander::begin(TwoWire &wire, int sda, int scl, uint32_t frequencyHz, uint16_t initialOutputs) {
    if (isReady() || initialOutputs > 0x0FFF || sda < 0 || scl < 0 || sda == scl ||
        !GpioPin::gpio(sda).validOutput() || !GpioPin::gpio(scl).validOutput() || !frequencyHz) return false;
    if (!wire.begin(sda, scl, frequencyHz)) return false;
    return beginOnBus(wire, initialOutputs);
}

bool CH422GExpander::beginOnBus(TwoWire &wire, uint16_t initialOutputs) {
    if (isReady() || initialOutputs > 0x0FFF) return false;
    if (!m_mutex) m_mutex = xSemaphoreCreateMutex();
    if (!m_mutex || xSemaphoreTake(m_mutex, portMAX_DELAY) != pdTRUE) return false;
    m_wire = &wire;
    // Load the latches before enabling outputs, avoiding an unnecessary all-HIGH write.
    const bool ok = writeRegister(0x38, static_cast<uint8_t>(initialOutputs)) &&
                    writeRegister(0x23, static_cast<uint8_t>(initialOutputs >> 8)) &&
                    writeRegister(0x24, 0x01);
    if (ok) m_outputs = initialOutputs;
    m_ready.store(ok);
    xSemaphoreGive(m_mutex);
    return ok;
}

bool CH422GExpander::configureOutput(uint8_t pin, bool initialHigh) {
    return digitalWrite(pin, initialHigh); // direction was set for the whole bank at begin()
}

bool CH422GExpander::digitalWrite(uint8_t pin, bool high) {
    if (!isReady() || !canOutput(pin) || xSemaphoreTake(m_mutex, portMAX_DELAY) != pdTRUE) return false;
    const uint16_t mask = uint16_t(1U << pin);
    const uint16_t next = high ? uint16_t(m_outputs | mask) : uint16_t(m_outputs & ~mask);
    const bool ok = writeRegister(pin < 8 ? 0x38 : 0x23,
                                  static_cast<uint8_t>(pin < 8 ? next : (next >> 8)));
    if (ok) m_outputs = next;
    xSemaphoreGive(m_mutex);
    return ok;
}
