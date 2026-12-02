/*
 * EDGEwx display example / exemplo de tela
 * Device ID: 20
 * Placa: Waveshare 10.1in Touch capacitive DSI
 * Chip: ESP32P4_EMBEDDED
 * Display: JD9365 - DSI
 * Tela efetiva: 800 x 1280; rotacao: 0 graus
 * Touch: GSL3680
 * Camera: None
 * Barramento: MIPI DSI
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
 * DISP_RST = 27
 * TOUCH_SCL = 8
 * TOUCH_SDA = 7
 * TOUCH_INT = 21
 * TOUCH_RST = 22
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
#include <fonts/RobotoBold/RobotoBold20pt7b.h>
#include <fonts/RobotoBold/RobotoBold9pt7b.h>
#include <cmath>

#define FORMAT_SPIFFS_IF_FAILED false
const int DISPLAY_W = 800;
const int DISPLAY_H = 1280;
const int TOUCH_MAP_X0 = 0;
const int TOUCH_MAP_X1 = 800;
const int TOUCH_MAP_Y0 = 0;
const int TOUCH_MAP_Y1 = 1280;
const bool TOUCH_SWAP_XY = false;
const bool TOUCH_INVERT_X = false;
const bool TOUCH_INVERT_Y = false;
const int DISP_RST = 27;
const int TOUCH_SCL = 8;
const int TOUCH_SDA = 7;
const int TOUCH_INT = 21;
const int TOUCH_RST = 22;
const uint8_t rotationScreen = 0;
const bool isIPS = true;

void loadWidgets();
void DisplayLab();
void w_20_touch_switch_cb();

#define DISP_LED 23
Arduino_ESP32DSIPanel *bus = nullptr;
Arduino_DSI_Display *tft = nullptr;
DisplayWX myDisplay;
bool touch_test = false;
ToggleButton w_20_touch_switch(56, 960, 0);
Led w_21_touch_indicator(340, 998, 0);
Led *widgets_Led[] = {&w_21_touch_indicator};
ToggleButton *widgets_ToggleButton[] = {&w_20_touch_switch};

void setup() {
    Serial.begin(115200);
    bus = new Arduino_ESP32DSIPanel(
        20 /* hsync_pulse_width */, 20 /* hsync_back_porch */, 40 /* hsync_front_porch */,
        4 /* vsync_pulse_width */, 8 /*vsync_back_porch  */, 20 /* vsync_front_porch */,
        60000000 /* prefer_speed */);
    tft = new Arduino_DSI_Display(
        800 /* width default */, 1280 /* height default */, bus, rotationScreen, true,
        DISP_RST, jd9365_init_operations, sizeof(jd9365_init_operations) / sizeof(lcd_init_cmd_t));
    tft->begin();
    #if defined(DISP_LED)
    pinMode(DISP_LED, OUTPUT);
    digitalWrite(DISP_LED, HIGH);
    #endif
    myDisplay.setDrawObject(tft);
    myDisplay.setTouchCorners(TOUCH_MAP_X0, TOUCH_MAP_X1, TOUCH_MAP_Y0, TOUCH_MAP_Y1);
    myDisplay.setInvertAxis(TOUCH_INVERT_X, TOUCH_INVERT_Y);
    myDisplay.setSwapAxis(TOUCH_SWAP_XY);
    myDisplay.startTouchGSL3680(DISPLAY_W, DISPLAY_H, rotationScreen, TOUCH_SDA, TOUCH_SCL, TOUCH_INT, TOUCH_RST);
    //myDisplay.enableTouchLog();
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
    myDisplay.printText("EDGEWX / DISPLAY LAB", 36, 41, L_BASELINE, CFK_COLOR038, CFK_GREY1, &RobotoBold12pt7b, {36, 18, 262, 29}, true);
    myDisplay.printText("JD9365", 36, 106, L_BASELINE, CFK_WHITE, CFK_GREY1, &RobotoBold30pt7b, {36, 50, 207, 71}, true);
    myDisplay.printText("800 x 1280", 764, 110, R_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold15pt7b, {618, 82, 146, 35}, true);
    tft->fillRect(36, 145, 122, 6, CFK_COLOR074);
    tft->fillRect(157, 145, 122, 6, CFK_COLOR014);
    tft->fillRect(279, 145, 122, 6, CFK_COLOR020);
    tft->fillRect(400, 145, 122, 6, CFK_COLOR038);
    tft->fillRect(521, 145, 122, 6, CFK_COLOR050);
    tft->fillRect(643, 145, 122, 6, CFK_COLOR062);
    tft->fillRoundRect(36, 169, 728, 346, 12, CFK_GREY2);
    tft->fillRoundRect(36, 527, 728, 346, 12, CFK_GREY2);
    tft->fillRoundRect(36, 884, 728, 346, 12, CFK_GREY2);
    tft->fillCircle(147, 318, 71, CFK_COLOR074);
    tft->fillCircle(259, 318, 71, CFK_COLOR038);
    tft->fillCircle(203, 356, 51, CFK_COLOR014);
    myDisplay.printText("RGB COLOR", 516, 339, C_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoBold20pt7b, {411, 302, 211, 47}, true);
    tft->fillCircle(203, 700, 76, CFK_COLOR050);
    tft->fillCircle(203, 700, 52, CFK_GREY2);
    tft->fillCircle(203, 700, 27, CFK_COLOR062);
    myDisplay.printText("GEOMETRY", 516, 714, C_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoBold20pt7b, {414, 677, 205, 47}, true);
    myDisplay.printText("TOUCH / TAP TO TEST", 56, 1212, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoBold20pt7b, {56, 1175, 398, 47}, true);
    myDisplay.printText("ESP32P4 / GSL3680", 36, 1259, L_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold9pt7b, {36, 1242, 166, 22}, true);
    myDisplay.drawWidgetsOnScreen(0);
}

void loadWidgets() {
    {
        ToggleButtonConfig config{};
        config.callback = w_20_touch_switch_cb;
        config.height = 75;
        config.pressedColor = CFK_COLOR038;
        config.width = 240;
        w_20_touch_switch.setup(config);
    }
    {
        LedConfig config{};
        config.colorOff = CFK_GREY2;
        config.colorOn = CFK_COLOR038;
        config.initialState = touch_test;
        config.radius = 24;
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
