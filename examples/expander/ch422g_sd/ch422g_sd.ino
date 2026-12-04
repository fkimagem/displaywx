#include <displaywx.h>
#include <io/ch422g.h>

// Example wiring: Waveshare ESP32-S3-Touch-LCD-4.3B.
// The expander/bus must outlive DisplayWX and every mounted filesystem.
CH422GExpander expander;
DisplayWX myDisplay;

void setup() {
    Serial.begin(115200);
    // IO2/backlight and IO5/USB_SEL LOW; IO4/SD CS and resets HIGH.
    if (!expander.begin(Wire, 8, 9, 400000, 0x0FDB)) {
        Serial.println("Falha ao iniciar CH422G");
        return;
    }

    SDConfig sd;
    sd.spi = &SPI;
    sd.sck = 12;
    sd.miso = 13;
    sd.mosi = 11;
    sd.csType = GPIO_EXPANDER;
    sd.cs = 4; // IO4 do CH422G, nunca GPIO4 do ESP32
    sd.expander = &expander;
    if (!myDisplay.startSD(sd)) {
        Serial.println("Falha ao montar SD");
        if (!myDisplay.endSD()) Serial.println("Falha ao liberar CS; repetir endSD antes de reutilizar o SPI");
        return;
    }
    String text;
    if (myDisplay.readSDFile("/config.txt", text)) Serial.println(text);
    else Serial.println("/config.txt nao existe ou nao pode ser lido");
    if (!myDisplay.endSD()) Serial.println("Falha ao liberar SD");
}

void loop() { delay(100); }
