/*
 * Exemplo EDGEwx atualizado em 2026-12-02.
 * Device ID: 3
 * Placa: ES32S3 7in GT911
 * Chip: ESP32S3_EMBEDDED
 * Tela: 800 x 480; rotacao: 0 graus.
 * Fonte gerado pelo backend MCP atualizado; tela e eventos preservados.
 * Consulte relatorio-divergencias.md para as validacoes e o reteste em placa.
 * Aplique o user_setup.h desta pasta na raiz da biblioteca DisplayWX antes de compilar.
 * A copia de user_setup.h junto do sketch nao configura a biblioteca automaticamente.
 * GPIOs salvos (SD desativado neste exemplo):
 * DISP_IO_DE = 41
 * DISP_IO_VSYNC = 40
 * DISP_IO_HSYNC = 39
 * DISP_IO_PCLK = 42
 * DISP_IO_DATA0 = 15
 * DISP_IO_DATA1 = 7
 * DISP_IO_DATA2 = 6
 * DISP_IO_DATA3 = 5
 * DISP_IO_DATA4 = 4
 * DISP_IO_DATA5 = 9
 * DISP_IO_DATA6 = 46
 * DISP_IO_DATA7 = 3
 * DISP_IO_DATA8 = 8
 * DISP_IO_DATA9 = 16
 * DISP_IO_DATA10 = 1
 * DISP_IO_DATA11 = 14
 * DISP_IO_DATA12 = 21
 * DISP_IO_DATA13 = 47
 * DISP_IO_DATA14 = 48
 * DISP_IO_DATA15 = 45
 * DISP_LED = 2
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
const int DISP_IO_DE = 41;
const int DISP_IO_VSYNC = 40;
const int DISP_IO_HSYNC = 39;
const int DISP_IO_PCLK = 42;
const int DISP_IO_DATA0 = 15;
const int DISP_IO_DATA1 = 7;
const int DISP_IO_DATA2 = 6;
const int DISP_IO_DATA3 = 5;
const int DISP_IO_DATA4 = 4;
const int DISP_IO_DATA5 = 9;
const int DISP_IO_DATA6 = 46;
const int DISP_IO_DATA7 = 3;
const int DISP_IO_DATA8 = 8;
const int DISP_IO_DATA9 = 16;
const int DISP_IO_DATA10 = 1;
const int DISP_IO_DATA11 = 14;
const int DISP_IO_DATA12 = 21;
const int DISP_IO_DATA13 = 47;
const int DISP_IO_DATA14 = 48;
const int DISP_IO_DATA15 = 45;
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
    DISP_IO_DE, DISP_IO_VSYNC, DISP_IO_HSYNC, DISP_IO_PCLK,
    DISP_IO_DATA11, DISP_IO_DATA12, DISP_IO_DATA13, DISP_IO_DATA14, DISP_IO_DATA15,
    DISP_IO_DATA5, DISP_IO_DATA6, DISP_IO_DATA7, DISP_IO_DATA8, DISP_IO_DATA9, DISP_IO_DATA10,
    DISP_IO_DATA0, DISP_IO_DATA1, DISP_IO_DATA2, DISP_IO_DATA3, DISP_IO_DATA4,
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
