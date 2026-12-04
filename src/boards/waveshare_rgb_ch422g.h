#pragma once
#include "../io/ch422g.h"

// Waveshare ESP32-S3-Touch-LCD-4.3B, 800x480. Own one instance per board.
// begin() is a setup-only operation, before starting touch/tasks. Wire is shared
// with GT911. setBacklight() serializes output updates; no PWM on CH422G IO2.
// Legacy fixed board profile. New generated code should use CH422GExpander and
// sketch-defined GpioPin mappings. This object can also be passed to SDConfig.
class WaveshareRgbCh422g : public CH422GExpander {
public:
    WaveshareRgbCh422g() = default;
    WaveshareRgbCh422g(const WaveshareRgbCh422g&) = delete;
    WaveshareRgbCh422g& operator=(const WaveshareRgbCh422g&) = delete;
    bool begin(bool enableTouch = true);
    bool setBacklight(bool enabled);
private:
    bool boardReady = false;
};
