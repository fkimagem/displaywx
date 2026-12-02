/*
 * EDGEwx display example / exemplo de tela
 * Device ID: 9
 * Placa: TFT ILI9488 2.8in
 * Chip: ESP32S3
 * Display: ILI9488
 * Tela efetiva: 240 x 320; rotacao: 0 graus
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
 * DISP_MOSI = 11
 * DISP_MISO = 18
 * DISP_SCLK = 12
 * DISP_CS = 10
 * DISP_DC = 8
 * DISP_RST = 9
 * TOUCH_CS = 14
 * TOUCH_SCL = 12
 * TOUCH_MOSI = 11
 * TOUCH_MISO = 18
 * SD_MISO = -1
 * SD_MOSI = -1
 * SD_SCLK = -1
 * SD_CS = -1
 */

#if CONFIG_IDF_TARGET_ESP32S2 || CONFIG_IDF_TARGET_ESP32S3
#define VSPI FSPI
#endif
#include <SPI.h>
#include <Arduino_GFX_Library.h>
#include <displaywx.h>
#include <fonts/RobotoBold/RobotoBold5pt7b.h>
#include <fonts/RobotoBold/RobotoBold14pt7b.h>
#include <fonts/RobotoBold/RobotoBold6pt7b.h>
#include <cmath>

#define FORMAT_SPIFFS_IF_FAILED false
const int DISPLAY_W = 240;
const int DISPLAY_H = 320;
const int DISP_FREQUENCY = 27000000;
const int TOUCH_FREQUENCY = 2500000;
const bool TOUCH_INVERT_X = false;
const bool TOUCH_INVERT_Y = false;
const int TOUCH_MAP_X0 = 0;
const int TOUCH_MAP_X1 = 240;
const int TOUCH_MAP_Y0 = 0;
const int TOUCH_MAP_Y1 = 320;
const bool TOUCH_SWAP_XY = false;
const int DISP_MOSI = 11;
const int DISP_MISO = 18;
const int DISP_SCLK = 12;
const int DISP_CS = 10;
const int DISP_DC = 8;
const int DISP_RST = 9;
const int TOUCH_CS = 14;
const int TOUCH_SCL = 12;
const int TOUCH_MOSI = 11;
const int TOUCH_MISO = 18;
const uint8_t rotationScreen = 0;
const bool isIPS = false;

void loadWidgets();
void DisplayLab();
void w_18_touch_switch_cb();

SPIClass spiPrimary(FSPI);
Arduino_DataBus *bus = nullptr;
Arduino_GFX *tft = nullptr;
DisplayWX myDisplay;
bool touch_test = false;
ToggleButton w_18_touch_switch(26, 212, 0);
Led w_19_touch_indicator(154, 228, 0);
Led *widgets_Led[] = {&w_19_touch_indicator};
ToggleButton *widgets_ToggleButton[] = {&w_18_touch_switch};

void setup() {
    Serial.begin(115200);
    spiPrimary.begin(DISP_SCLK, DISP_MISO, DISP_MOSI);
    bus = new Arduino_HWSPI(DISP_DC, DISP_CS, DISP_SCLK, DISP_MOSI, DISP_MISO, &spiPrimary);
    tft = new Arduino_ILI9488_18bit(bus, DISP_RST, rotationScreen, isIPS);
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
        w_19_touch_indicator.setState(touch_test);
        myDisplay.finishCustomDraw();
    }
    delay(100);
}

void DisplayLab() {
    myDisplay.setBackgroundColor(CFK_GREY1);
    myDisplay.printText("EDGEWX / DISPLAY LAB", 10, 20, L_BASELINE, CFK_COLOR038, CFK_GREY1, &RobotoBold5pt7b, {10, 10, 110, 12}, true);
    myDisplay.printText("ILI9488", 10, 53, L_BASELINE, CFK_WHITE, CFK_GREY1, &RobotoBold14pt7b, {10, 27, 93, 33}, true);
    myDisplay.printText("240 x 320", 230, 62, R_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold6pt7b, {176, 51, 54, 15}, true);
    tft->fillRect(10, 71, 38, 4, CFK_COLOR074);
    tft->fillRect(47, 71, 38, 4, CFK_COLOR014);
    tft->fillRect(83, 71, 38, 4, CFK_COLOR020);
    tft->fillRect(120, 71, 38, 4, CFK_COLOR038);
    tft->fillRect(157, 71, 38, 4, CFK_COLOR050);
    tft->fillRect(193, 71, 38, 4, CFK_COLOR062);
    tft->fillCircle(42, 121, 26, CFK_COLOR074);
    tft->fillCircle(82, 121, 26, CFK_COLOR038);
    tft->fillCircle(62, 135, 19, CFK_COLOR014);
    tft->fillCircle(179, 125, 31, CFK_COLOR050);
    tft->fillCircle(179, 125, 21, CFK_GREY2);
    tft->fillCircle(179, 125, 11, CFK_COLOR062);
    myDisplay.printText("RGB COLOR", 62, 177, C_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold5pt7b, {35, 167, 54, 12}, true);
    myDisplay.printText("GEOMETRY", 179, 177, C_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold5pt7b, {153, 167, 53, 12}, true);
    tft->fillRoundRect(10, 196, 220, 88, 10, CFK_GREY2);
    myDisplay.printText("TOUCH / TAP TO TEST", 26, 271, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoBold6pt7b, {26, 260, 123, 15}, true);
    myDisplay.printText("ESP32S3 / XPT2046", 10, 308, L_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold5pt7b, {10, 298, 93, 12}, true);
    myDisplay.drawWidgetsOnScreen(0);
}

void loadWidgets() {
    {
        ToggleButtonConfig config{};
        config.callback = w_18_touch_switch_cb;
        config.height = 32;
        config.pressedColor = CFK_COLOR038;
        config.width = 100;
        w_18_touch_switch.setup(config);
    }
    {
        LedConfig config{};
        config.colorOff = CFK_GREY2;
        config.colorOn = CFK_COLOR038;
        config.initialState = touch_test;
        config.radius = 8;
        w_19_touch_indicator.setup(config);
    }
    myDisplay.setLed(widgets_Led, 1);
    myDisplay.setToggle(widgets_ToggleButton, 1);
    w_18_touch_switch.setStatus(touch_test, false);
}

void w_18_touch_switch_cb() {
    touch_test = w_18_touch_switch.getStatus();
    Serial.println(w_18_touch_switch.getStatus());
}
