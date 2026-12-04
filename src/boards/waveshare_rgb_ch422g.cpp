#include "waveshare_rgb_ch422g.h"
#include <Arduino.h>

bool WaveshareRgbCh422g::begin(bool enableTouch) {
    boardReady = false;
    bool ok = CH422GExpander::begin(Wire, 8, 9, 400000, 0x0FFB);
    if (ok) ok = digitalWrite(3, false);
    if (ok) { delay(10); ok = digitalWrite(3, true); }
    if (ok) delay(100);
    if (ok && enableTouch) {
        pinMode(4, OUTPUT);
        ::digitalWrite(4, LOW);
        delay(10);
        ok = digitalWrite(1, false);
        if (ok) { delay(100); ok = digitalWrite(1, true); }
        if (ok) delay(200);
        pinMode(4, INPUT); // Also release INT on an I2C failure.
        if (ok) delay(50);
    }
    boardReady = ok;
    return ok;
}

bool WaveshareRgbCh422g::setBacklight(bool enabled) {
    return boardReady && digitalWrite(2, enabled);
}
