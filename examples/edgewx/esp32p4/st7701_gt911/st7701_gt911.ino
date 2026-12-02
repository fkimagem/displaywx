/*
 * EDGEwx display example / exemplo de tela
 * Device ID: 24
 * Placa: Guition 4in Touch capacitive DSI
 * Chip: ESP32P4_EMBEDDED
 * Display: ST7701 - DSI
 * Tela efetiva: 480 x 800; rotacao: 0 graus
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
 * DISP_RST = 5
 * TOUCH_SCL = 8
 * TOUCH_SDA = 7
 * TOUCH_INT = -1
 * TOUCH_RST = -1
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
#include <fonts/RobotoBold/RobotoBold12pt7b.h>
#include <fonts/RobotoBold/RobotoBold11pt7b.h>
#include <fonts/RobotoBold/RobotoBold6pt7b.h>
#include <cmath>

#define FORMAT_SPIFFS_IF_FAILED false
const int DISPLAY_W = 480;
const int DISPLAY_H = 800;
const int TOUCH_MAP_X0 = 0;
const int TOUCH_MAP_X1 = 480;
const int TOUCH_MAP_Y0 = 0;
const int TOUCH_MAP_Y1 = 800;
const bool TOUCH_SWAP_XY = false;
const bool TOUCH_INVERT_X = false;
const bool TOUCH_INVERT_Y = false;
const int DISP_RST = 5;
const int TOUCH_SCL = 8;
const int TOUCH_SDA = 7;
const int TOUCH_INT = -1;
const int TOUCH_RST = -1;
const uint8_t rotationScreen = 0;
const bool isIPS = false;

void loadWidgets();
void DisplayLab();
void w_20_touch_switch_cb();

#define DISP_LED 23
Arduino_ESP32DSIPanel *bus = nullptr;
Arduino_DSI_Display *tft = nullptr;
DisplayWX myDisplay;
bool touch_test = false;
ToggleButton w_20_touch_switch(42, 596, 0);
Led w_21_touch_indicator(222, 618, 0);
Led *widgets_Led[] = {&w_21_touch_indicator};
ToggleButton *widgets_ToggleButton[] = {&w_20_touch_switch};

void setup() {
    Serial.begin(115200);
    bus = new Arduino_ESP32DSIPanel(
        12  /* hsync_pulse_width */,  42  /* hsync_back_porch */,  42  /* hsync_front_porch */,
        2   /* vsync_pulse_width */, 8   /* vsync_back_porch */,  166 /* vsync_front_porch */,
        34000000 /* prefer_speed */);
    tft = new Arduino_DSI_Display(
        480 /* width default */, 800 /* height default */, bus, rotationScreen, true,
        DISP_RST, st7701_init_operations, sizeof(st7701_init_operations) / sizeof(lcd_init_cmd_t));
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
        w_21_touch_indicator.setState(touch_test);
        myDisplay.finishCustomDraw();
    }
    delay(100);
}

void DisplayLab() {
    myDisplay.setBackgroundColor(CFK_GREY1);
    myDisplay.printText("EDGEWX / DISPLAY LAB", 22, 31, L_BASELINE, CFK_COLOR038, CFK_GREY1, &RobotoBold7pt7b, {22, 18, 153, 17}, true);
    myDisplay.printText("ST7701", 22, 80, L_BASELINE, CFK_WHITE, CFK_GREY1, &RobotoBold20pt7b, {22, 43, 138, 47}, true);
    myDisplay.printText("480 x 800", 458, 97, R_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold8pt7b, {386, 82, 72, 20}, true);
    tft->fillRect(22, 108, 74, 6, CFK_COLOR074);
    tft->fillRect(95, 108, 74, 6, CFK_COLOR014);
    tft->fillRect(167, 108, 74, 6, CFK_COLOR020);
    tft->fillRect(240, 108, 74, 6, CFK_COLOR038);
    tft->fillRect(313, 108, 74, 6, CFK_COLOR050);
    tft->fillRect(385, 108, 74, 6, CFK_COLOR062);
    tft->fillRoundRect(22, 132, 436, 198, 12, CFK_GREY2);
    tft->fillRoundRect(22, 342, 436, 198, 12, CFK_GREY2);
    tft->fillRoundRect(22, 552, 436, 198, 12, CFK_GREY2);
    tft->fillCircle(89, 217, 43, CFK_COLOR074);
    tft->fillCircle(156, 217, 43, CFK_COLOR038);
    tft->fillCircle(122, 240, 31, CFK_COLOR014);
    myDisplay.printText("RGB COLOR", 310, 229, C_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoBold12pt7b, {245, 207, 130, 29}, true);
    tft->fillCircle(122, 441, 46, CFK_COLOR050);
    tft->fillCircle(122, 441, 32, CFK_GREY2);
    tft->fillCircle(122, 441, 16, CFK_COLOR062);
    myDisplay.printText("GEOMETRY", 310, 449, C_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoBold12pt7b, {247, 427, 126, 29}, true);
    myDisplay.printText("TOUCH / TAP TO TEST", 42, 738, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoBold11pt7b, {42, 717, 224, 27}, true);
    myDisplay.printText("ESP32P4 / GT911", 22, 780, L_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold6pt7b, {22, 769, 97, 15}, true);
    myDisplay.drawWidgetsOnScreen(0);
}

void loadWidgets() {
    {
        ToggleButtonConfig config{};
        config.callback = w_20_touch_switch_cb;
        config.height = 45;
        config.pressedColor = CFK_COLOR038;
        config.width = 144;
        w_20_touch_switch.setup(config);
    }
    {
        LedConfig config{};
        config.colorOff = CFK_GREY2;
        config.colorOn = CFK_COLOR038;
        config.initialState = touch_test;
        config.radius = 16;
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
