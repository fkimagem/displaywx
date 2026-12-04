#include <displaywx.h>
#include <io/ch422g.h>

// Set the library's user_setup.h to DISP_DEFAULT + TOUCH_GT911.
// Example board: Waveshare ESP32-S3-Touch-LCD-4.3B (800x480).
CH422GExpander expander;
const GpioPin lcdReset = GpioPin::expanded(expander, 3);
const GpioPin backlight = GpioPin::expanded(expander, 2);
const GpioPin touchReset = GpioPin::expanded(expander, 1);
constexpr int TOUCH_INT = 4; // native ESP32 GPIO, independent of IO4/SD

DisplayWX myDisplay;
Arduino_ESP32RGBPanel *rgb = nullptr;
Arduino_RGB_Display *lcd = nullptr;

bool startBoard() {
    // Backlight off, SD deselected, resets released, USB_SEL low for USB.
    if (!expander.begin(Wire, 8, 9, 400000, 0x0FDB)) return false;
    if (!backlight.output(false) || !lcdReset.output(false)) return false;
    delay(10);
    if (!lcdReset.write(true)) return false;
    delay(100);

    pinMode(TOUCH_INT, OUTPUT);
    digitalWrite(TOUCH_INT, LOW); // GT911 address 0x5D
    delay(10);
    bool touchOk = touchReset.output(false);
    if (touchOk) { delay(100); touchOk = touchReset.write(true); }
    if (touchOk) delay(200);
    pinMode(TOUCH_INT, INPUT); // release INT even if I2C failed
    if (!touchOk) return false;
    delay(50);

    // RGB bus pins are ESP32 GPIOs, never expander pins. RGB order: R, G, B.
    rgb = new Arduino_ESP32RGBPanel(
        5, 3, 46, 7,
        1, 2, 42, 41, 40,
        39, 0, 45, 48, 47, 21,
        14, 38, 18, 17, 10,
        0, 8, 4, 8, 0, 8, 4, 8, 1, 16000000, false, 0, 0, 800 * 10);
    lcd = new Arduino_RGB_Display(800, 480, rgb, 0, true);
    if (!lcd->begin()) return false;
    lcd->fillScreen(0);
    if (!backlight.write(true)) return false;
    myDisplay.setDrawObject(lcd);
    myDisplay.setTouchCorners(0, 800, 0, 480);
    myDisplay.setInvertAxis(false, false);
    myDisplay.setSwapAxis(false);
    if (!myDisplay.startTouchGT911AfterReset(800, 480, 0, TOUCH_INT, 0x5D, &Wire)) return false;

    SDConfig sd;
    sd.spi = &SPI;
    sd.sck = 12; sd.miso = 13; sd.mosi = 11;
    sd.csType = GPIO_EXPANDER;
    sd.cs = 4;
    sd.expander = &expander; // same instance as reset and backlight
    if (!myDisplay.startSD(sd)) {
        myDisplay.endSD();
        return false;
    }
    return true;
}

void setup() {
    Serial.begin(115200);
    if (!startBoard()) {
        Serial.println("Falha ao iniciar placa/cartao");
        while (true) delay(1000);
    }
    String text;
    if (myDisplay.readSDFile("/config.txt", text)) Serial.println(text);
    // Add the generated widgets/screens here, then start the UI task.
    myDisplay.createTask(false, 3);
}

void loop() { delay(100); }
