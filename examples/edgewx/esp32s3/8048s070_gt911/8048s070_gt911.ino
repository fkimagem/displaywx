/*
 * EDGEwx display example / exemplo de tela
 * Device ID: 3
 * Placa: ES32S3 7in GT911
 * Chip: ESP32S3_EMBEDDED
 * Display: ESP32-8048S070
 * Tela efetiva: 800 x 480; rotacao: 0 graus
 * Touch: GT911
 * Camera: None
 * Barramento: RGB paralelo
 * SPI: Conforme inicializacao gerada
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
 * TOUCH_SCL = 20
 * TOUCH_SDA = 19
 * TOUCH_INT = -1
 * TOUCH_RST = 38
 * SD_MISO = -1
 * SD_MOSI = -1
 * SD_SCLK = -1
 * SD_CS = -1
 */

#include <SPI.h>
#include <Arduino_GFX_Library.h>
#include <displaywx.h>
#include <fonts/RobotoBold/RobotoBold12pt7b.h>
#include <fonts/RobotoBold/RobotoBold30pt7b.h>
#include <fonts/RobotoBold/RobotoBold15pt7b.h>
#include <fonts/RobotoBold/RobotoBold9pt7b.h>
#include <cmath>

#define FORMAT_SPIFFS_IF_FAILED false
const int DISPLAY_W = 800;
const int DISPLAY_H = 480;
const int TOUCH_MAP_X0 = 0;
const int TOUCH_MAP_X1 = 800;
const int TOUCH_MAP_Y0 = 0;
const int TOUCH_MAP_Y1 = 480;
const bool TOUCH_SWAP_XY = false;
const bool TOUCH_INVERT_X = false;
const bool TOUCH_INVERT_Y = false;
const int TOUCH_SCL = 20;
const int TOUCH_SDA = 19;
const int TOUCH_INT = -1;
const int TOUCH_RST = 38;
const uint8_t rotationScreen = 0;
const bool isIPS = false;

void loadWidgets();
void DisplayLab();
void w_21_touch_switch_cb();

#define DISP_LED 2
Arduino_ESP32RGBPanel *bus = nullptr;
Arduino_RGB_Display *tft = nullptr;
DisplayWX myDisplay;
bool touch_test = false;
ToggleButton w_21_touch_switch(557, 242, 0);
Led w_22_touch_indicator(701, 262, 0);
Led *widgets_Led[] = {&w_22_touch_indicator};
ToggleButton *widgets_ToggleButton[] = {&w_21_touch_switch};

void setup() {
    Serial.begin(115200);
    bus = new Arduino_ESP32RGBPanel(
    41 /* DE */, 40 /* VSYNC */, 39 /* HSYNC */, 42 /* PCLK */,
    14 /* R0 */, 21 /* R1 */, 47 /* R2 */, 48 /* R3 */, 45 /* R4 */,
    9 /* G0 */, 46 /* G1 */, 3 /* G2 */, 8 /* G3 */, 16 /* G4 */, 1 /* G5 */,
    15 /* B0 */, 7 /* B1 */, 6 /* B2 */, 5 /* B3 */, 4 /* B4 */,
    0 /* hsync_polarity */, 180 /* hsync_front_porch */, 30 /* hsync_pulse_width */, 16 /* hsync_back_porch */,
    0 /* vsync_polarity */, 13 /* vsync_front_porch */, 4 /* vsync_pulse_width */, 31 /* vsync_back_porch */,
    1 /* pclk_active_neg */, 10000000 /* prefer_speed */, isIPS /* useBigEndian */,
    0 /* de_idle_high */, 0 /* pclk_idle_high */, 0 /* bounce_buffer_size_px */);
    tft = new Arduino_RGB_Display(
    800, 480, bus,
    rotationScreen, true);
    tft->begin();
    #if defined(DISP_LED)
    pinMode(DISP_LED, OUTPUT);
    digitalWrite(DISP_LED, HIGH);
    #endif
    myDisplay.setDrawObject(tft);
    myDisplay.setTouchCorners(TOUCH_MAP_X0, TOUCH_MAP_X1, TOUCH_MAP_Y0, TOUCH_MAP_Y1);
    myDisplay.setInvertAxis(TOUCH_INVERT_X, TOUCH_INVERT_Y);
    myDisplay.setSwapAxis(TOUCH_SWAP_XY);
    myDisplay.startTouchGT911(DISPLAY_W, DISPLAY_H, rotationScreen, TOUCH_SDA, TOUCH_SCL, TOUCH_INT, TOUCH_RST);
    //myDisplay.enableTouchLog();
    loadWidgets();
    myDisplay.loadScreen(DisplayLab);
    myDisplay.createTask(false, 3);
}

void loop() {
    if (myDisplay.startCustomDraw(5)) {
        w_22_touch_indicator.setState(touch_test);
        myDisplay.finishCustomDraw();
    }
    delay(100);
}

void DisplayLab() {
    myDisplay.setBackgroundColor(CFK_GREY1);
    myDisplay.printText("EDGEWX / DISPLAY LAB", 36, 41, L_BASELINE, CFK_COLOR038, CFK_GREY1, &RobotoBold12pt7b, {36, 18, 262, 29}, true);
    myDisplay.printText("8048S070", 36, 106, L_BASELINE, CFK_WHITE, CFK_GREY1, &RobotoBold30pt7b, {36, 50, 274, 71}, true);
    myDisplay.printText("800 x 480", 764, 87, R_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold15pt7b, {635, 59, 129, 35}, true);
    tft->fillRect(36, 130, 122, 6, CFK_COLOR074);
    tft->fillRect(157, 130, 122, 6, CFK_COLOR014);
    tft->fillRect(279, 130, 122, 6, CFK_COLOR020);
    tft->fillRect(400, 130, 122, 6, CFK_COLOR038);
    tft->fillRect(521, 130, 122, 6, CFK_COLOR050);
    tft->fillRect(643, 130, 122, 6, CFK_COLOR062);
    tft->fillRoundRect(36, 154, 235, 276, 12, CFK_GREY2);
    tft->fillRoundRect(283, 154, 235, 276, 12, CFK_GREY2);
    tft->fillRoundRect(529, 154, 235, 276, 12, CFK_GREY2);
    myDisplay.printText("RGB COLOR", 153, 411, C_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoBold12pt7b, {88, 388, 130, 29}, true);
    myDisplay.printText("GEOMETRY", 400, 411, C_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoBold12pt7b, {337, 388, 126, 29}, true);
    myDisplay.printText("TOUCH / TAP", 647, 411, C_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoBold12pt7b, {575, 388, 145, 29}, true);
    tft->fillCircle(116, 262, 48, CFK_COLOR074);
    tft->fillCircle(191, 262, 48, CFK_COLOR038);
    tft->fillCircle(153, 287, 35, CFK_COLOR014);
    tft->fillCircle(400, 273, 71, CFK_COLOR050);
    tft->fillCircle(400, 273, 49, CFK_GREY2);
    tft->fillCircle(400, 273, 25, CFK_COLOR062);
    myDisplay.printText("ESP32S3 / GT911", 36, 459, L_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold9pt7b, {36, 442, 145, 22}, true);
    myDisplay.drawWidgetsOnScreen(0);
}

void loadWidgets() {
    {
        ToggleButtonConfig config{};
        config.callback = w_21_touch_switch_cb;
        config.height = 40;
        config.pressedColor = CFK_COLOR038;
        config.width = 108;
        w_21_touch_switch.setup(config);
    }
    {
        LedConfig config{};
        config.colorOff = CFK_GREY2;
        config.colorOn = CFK_COLOR038;
        config.initialState = touch_test;
        config.radius = 16;
        w_22_touch_indicator.setup(config);
    }
    myDisplay.setLed(widgets_Led, 1);
    myDisplay.setToggle(widgets_ToggleButton, 1);
    w_21_touch_switch.setStatus(touch_test, false);
}

void w_21_touch_switch_cb() {
    touch_test = w_21_touch_switch.getStatus();
    Serial.println(w_21_touch_switch.getStatus());
}
