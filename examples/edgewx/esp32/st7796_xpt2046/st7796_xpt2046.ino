/*
 * EDGEwx display example / exemplo de tela
 * Device ID: 28
 * Placa: Guition 3.5in Touch resistive
 * Chip: ESP32_EMBEDDED
 * Display: ST7796 - EMBED
 * Tela efetiva: 320 x 480; rotacao: 0 graus
 * Touch: XPT2046
 * Camera: None
 * Barramento: SPI hardware
 * SPI: Display + Touch no mesmo objeto SPI
 *
 * Antes de compilar no seu ESP32:
 * 1. Selecione a placa/chip indicado e confira as ligacoes abaixo.
 * 2. Guarde uma copia do user_setup.h atual da biblioteca displaywx.
 * 3. Aplique o user_setup.h desta pasta na raiz da biblioteca displaywx.
 *    A biblioteca le seu proprio user_setup.h; a copia no sketch nao e aplicada automaticamente.
 * 4. Consulte relatorio-divergencias.md na raiz examples/edgewx.
 * Este exemplo foi gerado pelo MCP; nao foi compilado, carregado ou testado em hardware nesta entrega.
 *
 * Pinos configurados no projeto:
 * Cartao SD: desativado neste exemplo; os sinais SD_ abaixo nao sao inicializados.
 * DISP_RST = -1
 * DISP_DC = 2
 * DISP_CS = 15
 * DISP_SCLK = 14
 * DISP_MISO = 12
 * DISP_MOSI = 13
 * TOUCH_CS = 33
 * TOUCH_SCL = 14
 * TOUCH_MOSI = 13
 * TOUCH_MISO = 12
 * SD_MISO = -1
 * SD_MOSI = -1
 * SD_SCLK = -1
 * SD_CS = -1
 */

#include <SPI.h>
#include <Arduino_GFX_Library.h>
#include <displaywx.h>
#include <fonts/RobotoBold/RobotoBold7pt7b.h>
#include <fonts/RobotoBold/RobotoBold20pt7b.h>
#include <fonts/RobotoBold/RobotoBold8pt7b.h>
#include <fonts/RobotoBold/RobotoBold6pt7b.h>
#include <cmath>

#define FORMAT_SPIFFS_IF_FAILED false
const int DISPLAY_W = 320;
const int DISPLAY_H = 480;
const int DISP_FREQUENCY = 27000000;
const int TOUCH_FREQUENCY = 2500000;
const bool TOUCH_INVERT_X = false;
const bool TOUCH_INVERT_Y = false;
const int TOUCH_MAP_X0 = 0;
const int TOUCH_MAP_X1 = 320;
const int TOUCH_MAP_Y0 = 0;
const int TOUCH_MAP_Y1 = 480;
const bool TOUCH_SWAP_XY = false;
const int DISP_RST = -1;
const int DISP_DC = 2;
const int DISP_CS = 15;
const int DISP_SCLK = 14;
const int DISP_MISO = 12;
const int DISP_MOSI = 13;
const int TOUCH_CS = 33;
const int TOUCH_SCL = 14;
const int TOUCH_MOSI = 13;
const int TOUCH_MISO = 12;
const uint8_t rotationScreen = 0;
const bool isIPS = false;

void loadWidgets();
void DisplayLab();
void w_20_touch_switch_cb();

SPIClass spiPrimary(HSPI);
Arduino_DataBus *bus = nullptr;
Arduino_GFX *tft = nullptr;
const int DISP_LED = 27;
DisplayWX myDisplay;
bool touch_test = false;
ToggleButton w_20_touch_switch(34, 359, 0);
Led w_21_touch_indicator(158, 374, 0);
Led *widgets_Led[] = {&w_21_touch_indicator};
ToggleButton *widgets_ToggleButton[] = {&w_20_touch_switch};

void setup() {
    Serial.begin(115200);
    spiPrimary.begin(DISP_SCLK, DISP_MISO, DISP_MOSI);
    pinMode(DISP_LED, OUTPUT);
    digitalWrite(DISP_LED, HIGH);
    bus = new Arduino_HWSPI(DISP_DC, DISP_CS, DISP_SCLK, DISP_MOSI, DISP_MISO, &spiPrimary);
    tft = new Arduino_ST7796(bus, DISP_RST, rotationScreen, isIPS, 320, 480);
    tft->begin(DISP_FREQUENCY);
    myDisplay.setDrawObject(tft);
    myDisplay.setTouchCorners(TOUCH_MAP_X0, TOUCH_MAP_X1, TOUCH_MAP_Y0, TOUCH_MAP_Y1);
    myDisplay.setInvertAxis(TOUCH_INVERT_X, TOUCH_INVERT_Y);
    myDisplay.setSwapAxis(TOUCH_SWAP_XY);
    myDisplay.startTouchXPT2046(DISPLAY_W, DISPLAY_H, rotationScreen, TOUCH_CS, &spiPrimary, tft, TOUCH_FREQUENCY, DISP_FREQUENCY, DISP_CS);
    //myDisplay.enableTouchLog();
    //myDisplay.recalibrate();
    myDisplay.checkCalibration();
    loadWidgets();
    myDisplay.loadScreen(DisplayLab);
    myDisplay.createTask(false, 3);
}

void loop() {
    if (myDisplay.startCustomDraw(5)) {
        w_21_touch_indicator.setState(touch_test);
        myDisplay.finishCustomDraw();
    }
    delay(100);
}

void DisplayLab() {
    myDisplay.setBackgroundColor(CFK_GREY1);
    myDisplay.printText("EDGEWX / DISPLAY LAB", 14, 31, L_BASELINE, CFK_COLOR038, CFK_GREY1, &RobotoBold7pt7b, {14, 18, 153, 17}, true);
    myDisplay.printText("ST7796", 14, 80, L_BASELINE, CFK_WHITE, CFK_GREY1, &RobotoBold20pt7b, {14, 43, 138, 47}, true);
    myDisplay.printText("320 x 480", 306, 97, R_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold8pt7b, {234, 82, 72, 20}, true);
    tft->fillRect(14, 108, 50, 6, CFK_COLOR074);
    tft->fillRect(63, 108, 50, 6, CFK_COLOR014);
    tft->fillRect(111, 108, 50, 6, CFK_COLOR020);
    tft->fillRect(160, 108, 50, 6, CFK_COLOR038);
    tft->fillRect(209, 108, 50, 6, CFK_COLOR050);
    tft->fillRect(257, 108, 50, 6, CFK_COLOR062);
    tft->fillRoundRect(14, 132, 292, 91, 12, CFK_GREY2);
    tft->fillRoundRect(14, 235, 292, 91, 12, CFK_GREY2);
    tft->fillRoundRect(14, 339, 292, 91, 12, CFK_GREY2);
    tft->fillCircle(64, 171, 22, CFK_COLOR074);
    tft->fillCircle(98, 171, 22, CFK_COLOR038);
    tft->fillCircle(81, 183, 16, CFK_COLOR014);
    myDisplay.printText("RGB COLOR", 207, 178, C_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoBold8pt7b, {164, 163, 87, 20}, true);
    tft->fillCircle(81, 281, 31, CFK_COLOR050);
    tft->fillCircle(81, 281, 21, CFK_GREY2);
    tft->fillCircle(81, 281, 11, CFK_COLOR062);
    myDisplay.printText("GEOMETRY", 207, 286, C_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoBold8pt7b, {165, 271, 84, 20}, true);
    myDisplay.printText("TOUCH / TAP TO TEST", 34, 421, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoBold7pt7b, {34, 408, 143, 17}, true);
    myDisplay.printText("ESP32 / XPT2046", 14, 460, L_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold6pt7b, {14, 449, 97, 15}, true);
    myDisplay.drawWidgetsOnScreen(0);
}

void loadWidgets() {
    {
        ToggleButtonConfig config{};
        config.callback = w_20_touch_switch_cb;
        config.height = 30;
        config.pressedColor = CFK_COLOR038;
        config.width = 96;
        w_20_touch_switch.setup(config);
    }
    {
        LedConfig config{};
        config.colorOff = CFK_GREY2;
        config.colorOn = CFK_COLOR038;
        config.initialState = touch_test;
        config.radius = 8;
        w_21_touch_indicator.setup(config);
    }
    myDisplay.setLed(widgets_Led, 1);
    myDisplay.setToggle(widgets_ToggleButton, 1);
    w_20_touch_switch.setStatus(touch_test, false);
}

void w_20_touch_switch_cb() {
    touch_test = w_20_touch_switch.getStatus();
    Serial.println(w_20_touch_switch.getStatus());
}
