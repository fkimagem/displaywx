/*
 * EDGEwx display example / exemplo de tela
 * Device ID: 22
 * Placa: Guition 7in Touch capacitive DSI
 * Chip: ESP32P4_EMBEDDED
 * Display: JD9165 - DSI
 * Tela efetiva: 1024 x 600; rotacao: 0 graus
 * Touch: GT911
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
 * TOUCH_INT = -1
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
#include <fonts/RobotoBold/RobotoBold9pt7b.h>
#include <cmath>

#define FORMAT_SPIFFS_IF_FAILED false
const int DISPLAY_W = 1024;
const int DISPLAY_H = 600;
const int TOUCH_MAP_X0 = 0;
const int TOUCH_MAP_X1 = 1024;
const int TOUCH_MAP_Y0 = 0;
const int TOUCH_MAP_Y1 = 600;
const bool TOUCH_SWAP_XY = false;
const bool TOUCH_INVERT_X = false;
const bool TOUCH_INVERT_Y = false;
const int DISP_RST = 27;
const int TOUCH_SCL = 8;
const int TOUCH_SDA = 7;
const int TOUCH_INT = -1;
const int TOUCH_RST = 22;
const uint8_t rotationScreen = 0;
const bool isIPS = false;

void loadWidgets();
void DisplayLab();
void w_21_touch_switch_cb();

#define DISP_LED 23
Arduino_ESP32DSIPanel *bus = nullptr;
Arduino_DSI_Display *tft = nullptr;
DisplayWX myDisplay;
bool touch_test = false;
ToggleButton w_21_touch_switch(712, 281, 0);
Led w_22_touch_indicator(887, 301, 0);
Led *widgets_Led[] = {&w_22_touch_indicator};
ToggleButton *widgets_ToggleButton[] = {&w_21_touch_switch};

void setup() {
    Serial.begin(115200);
    bus = new Arduino_ESP32DSIPanel(
        40 /* hsync_pulse_width */, 160 /* hsync_back_porch */, 160 /* hsync_front_porch */,
        10 /* vsync_pulse_width */, 23 /*vsync_back_porch  */, 12 /* vsync_front_porch */,
        48000000 /* prefer_speed */);
    tft = new Arduino_DSI_Display(
        1024 /* width default */, 600 /* height default */, bus, rotationScreen, true,
        DISP_RST, jd9165_init_operations, sizeof(jd9165_init_operations) / sizeof(lcd_init_cmd_t));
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
    myDisplay.printText("EDGEWX / DISPLAY LAB", 46, 41, L_BASELINE, CFK_COLOR038, CFK_GREY1, &RobotoBold12pt7b, {46, 18, 262, 29}, true);
    myDisplay.printText("JD9165", 46, 106, L_BASELINE, CFK_WHITE, CFK_GREY1, &RobotoBold30pt7b, {46, 50, 207, 71}, true);
    myDisplay.printText("1024 x 600", 978, 87, R_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold15pt7b, {832, 59, 146, 35}, true);
    tft->fillRect(46, 130, 156, 6, CFK_COLOR074);
    tft->fillRect(201, 130, 156, 6, CFK_COLOR014);
    tft->fillRect(357, 130, 156, 6, CFK_COLOR020);
    tft->fillRect(512, 130, 156, 6, CFK_COLOR038);
    tft->fillRect(667, 130, 156, 6, CFK_COLOR050);
    tft->fillRect(823, 130, 156, 6, CFK_COLOR062);
    tft->fillRoundRect(46, 154, 303, 396, 12, CFK_GREY2);
    tft->fillRoundRect(361, 154, 303, 396, 12, CFK_GREY2);
    tft->fillRoundRect(675, 154, 303, 396, 12, CFK_GREY2);
    myDisplay.printText("RGB COLOR", 197, 531, C_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoBold12pt7b, {132, 508, 130, 29}, true);
    myDisplay.printText("GEOMETRY", 512, 531, C_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoBold12pt7b, {449, 508, 126, 29}, true);
    myDisplay.printText("TOUCH / TAP", 827, 531, C_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoBold12pt7b, {755, 508, 145, 29}, true);
    tft->fillCircle(149, 308, 62, CFK_COLOR074);
    tft->fillCircle(246, 308, 62, CFK_COLOR038);
    tft->fillCircle(197, 342, 45, CFK_COLOR014);
    tft->fillCircle(512, 324, 92, CFK_COLOR050);
    tft->fillCircle(512, 324, 63, CFK_GREY2);
    tft->fillCircle(512, 324, 32, CFK_COLOR062);
    myDisplay.printText("ESP32P4 / GT911", 46, 579, L_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold9pt7b, {46, 562, 146, 22}, true);
    myDisplay.drawWidgetsOnScreen(0);
}

void loadWidgets() {
    {
        ToggleButtonConfig config{};
        config.callback = w_21_touch_switch_cb;
        config.height = 40;
        config.pressedColor = CFK_COLOR038;
        config.width = 139;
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
