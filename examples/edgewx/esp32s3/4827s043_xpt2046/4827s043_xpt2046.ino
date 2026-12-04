/*
 * Exemplo EDGEwx atualizado em 2026-12-02.
 * Device ID: 2
 * Placa: ESP32S3 4.3in XPT2046
 * Chip: ESP32S3_EMBEDDED
 * Tela: 480 x 272; rotacao: 0 graus.
 * Fonte gerado pelo backend MCP atualizado; tela e eventos preservados.
 * Consulte relatorio-divergencias.md para as validacoes e o reteste em placa.
 * Aplique o user_setup.h desta pasta na raiz da biblioteca DisplayWX antes de compilar.
 * A copia de user_setup.h junto do sketch nao configura a biblioteca automaticamente.
 * GPIOs salvos (SD desativado neste exemplo):
 * DISP_IO_DE = 40
 * DISP_IO_VSYNC = 41
 * DISP_IO_HSYNC = 39
 * DISP_IO_PCLK = 42
 * DISP_IO_DATA0 = 8
 * DISP_IO_DATA1 = 3
 * DISP_IO_DATA2 = 46
 * DISP_IO_DATA3 = 9
 * DISP_IO_DATA4 = 1
 * DISP_IO_DATA5 = 5
 * DISP_IO_DATA6 = 6
 * DISP_IO_DATA7 = 7
 * DISP_IO_DATA8 = 15
 * DISP_IO_DATA9 = 16
 * DISP_IO_DATA10 = 4
 * DISP_IO_DATA11 = 45
 * DISP_IO_DATA12 = 48
 * DISP_IO_DATA13 = 47
 * DISP_IO_DATA14 = 21
 * DISP_IO_DATA15 = 14
 * DISP_LED = 2
 * TOUCH_CS = 38
 * TOUCH_SCL = 12
 * TOUCH_MOSI = 11
 * TOUCH_MISO = 13
 * SD_MISO = 13
 * SD_MOSI = 11
 * SD_SCLK = 12
 * SD_CS = 38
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
const int DISPLAY_W = 480;
const int DISPLAY_H = 272;
const int TOUCH_FREQUENCY = 2500000;
const bool TOUCH_INVERT_X = false;
const bool TOUCH_INVERT_Y = false;
const int TOUCH_MAP_X0 = 0;
const int TOUCH_MAP_X1 = 480;
const int TOUCH_MAP_Y0 = 0;
const int TOUCH_MAP_Y1 = 272;
const bool TOUCH_SWAP_XY = false;
const int DISP_IO_DE = 40;
const int DISP_IO_VSYNC = 41;
const int DISP_IO_HSYNC = 39;
const int DISP_IO_PCLK = 42;
const int DISP_IO_DATA0 = 8;
const int DISP_IO_DATA1 = 3;
const int DISP_IO_DATA2 = 46;
const int DISP_IO_DATA3 = 9;
const int DISP_IO_DATA4 = 1;
const int DISP_IO_DATA5 = 5;
const int DISP_IO_DATA6 = 6;
const int DISP_IO_DATA7 = 7;
const int DISP_IO_DATA8 = 15;
const int DISP_IO_DATA9 = 16;
const int DISP_IO_DATA10 = 4;
const int DISP_IO_DATA11 = 45;
const int DISP_IO_DATA12 = 48;
const int DISP_IO_DATA13 = 47;
const int DISP_IO_DATA14 = 21;
const int DISP_IO_DATA15 = 14;
const int TOUCH_CS = 38;
const int TOUCH_SCL = 12;
const int TOUCH_MOSI = 11;
const int TOUCH_MISO = 13;
const uint8_t rotationScreen = 0;
const bool isIPS = false;

void loadWidgets();
void DisplayLab();
void w_21_touch_switch_cb();

SPIClass spiPrimary(FSPI);
#define DISP_LED 2
Arduino_ESP32RGBPanel *bus = nullptr;
Arduino_RGB_Display *tft = nullptr;
DisplayWX myDisplay;
bool touch_test = false;
ToggleButton w_21_touch_switch(337, 147, 0);
Led w_22_touch_indicator(428, 161, 0);
Led *widgets_Led[] = {&w_22_touch_indicator};
ToggleButton *widgets_ToggleButton[] = {&w_21_touch_switch};

void setup() {
    Serial.begin(115200);
    spiPrimary.begin(TOUCH_SCL, TOUCH_MISO, TOUCH_MOSI);
    bus = new Arduino_ESP32RGBPanel(
    DISP_IO_DE, DISP_IO_VSYNC, DISP_IO_HSYNC, DISP_IO_PCLK,
    DISP_IO_DATA11, DISP_IO_DATA12, DISP_IO_DATA13, DISP_IO_DATA14, DISP_IO_DATA15,
    DISP_IO_DATA5, DISP_IO_DATA6, DISP_IO_DATA7, DISP_IO_DATA8, DISP_IO_DATA9, DISP_IO_DATA10,
    DISP_IO_DATA0, DISP_IO_DATA1, DISP_IO_DATA2, DISP_IO_DATA3, DISP_IO_DATA4,
    0 /* hsync_polarity */, 1 /* hsync_front_porch */, 1 /* hsync_pulse_width */, 43 /* hsync_back_porch */,
    0 /* vsync_polarity */, 3 /* vsync_front_porch */, 1 /* vsync_pulse_width */, 12 /* vsync_back_porch */,
    1 /* pclk_active_neg */, 10000000 /* prefer_speed */, isIPS /* useBigEndian */,
    0 /* de_idle_high */, 0 /* pclk_idle_high */, 0 /* bounce_buffer_size_px */);
    tft = new Arduino_RGB_Display(
    480, 272, bus,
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
    myDisplay.startTouchXPT2046(DISPLAY_W, DISPLAY_H, rotationScreen, TOUCH_CS, &spiPrimary, tft, TOUCH_FREQUENCY);
    //myDisplay.enableTouchLog();
    //myDisplay.recalibrate();
    myDisplay.checkCalibration();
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
    myDisplay.printText("EDGEWX / DISPLAY LAB", 22, 31, L_BASELINE, CFK_COLOR038, CFK_GREY1, &RobotoBold7pt7b, {22, 18, 153, 17}, true);
    myDisplay.printText("4827S043", 22, 80, L_BASELINE, CFK_WHITE, CFK_GREY1, &RobotoBold20pt7b, {22, 43, 181, 47}, true);
    myDisplay.printText("480 x 272", 458, 65, R_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold8pt7b, {386, 50, 72, 20}, true);
    tft->fillRect(22, 87, 74, 6, CFK_COLOR074);
    tft->fillRect(95, 87, 74, 6, CFK_COLOR014);
    tft->fillRect(167, 87, 74, 6, CFK_COLOR020);
    tft->fillRect(240, 87, 74, 6, CFK_COLOR038);
    tft->fillRect(313, 87, 74, 6, CFK_COLOR050);
    tft->fillRect(385, 87, 74, 6, CFK_COLOR062);
    tft->fillRoundRect(22, 111, 137, 111, 12, CFK_GREY2);
    tft->fillRoundRect(171, 111, 137, 111, 12, CFK_GREY2);
    tft->fillRoundRect(321, 111, 137, 111, 12, CFK_GREY2);
    myDisplay.printText("RGB COLOR", 91, 208, C_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoBold6pt7b, {59, 197, 65, 15}, true);
    myDisplay.printText("GEOMETRY", 240, 208, C_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoBold6pt7b, {209, 197, 63, 15}, true);
    myDisplay.printText("TOUCH / TAP", 389, 208, C_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoBold6pt7b, {353, 197, 73, 15}, true);
    tft->fillCircle(71, 154, 25, CFK_COLOR074);
    tft->fillCircle(110, 154, 25, CFK_COLOR038);
    tft->fillCircle(91, 168, 19, CFK_COLOR014);
    tft->fillCircle(240, 159, 37, CFK_COLOR050);
    tft->fillCircle(240, 159, 25, CFK_GREY2);
    tft->fillCircle(240, 159, 13, CFK_COLOR062);
    myDisplay.printText("ESP32S3 / XPT2046", 22, 252, L_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold6pt7b, {22, 241, 111, 15}, true);
    myDisplay.drawWidgetsOnScreen(0);
}

void loadWidgets() {
    {
        ToggleButtonConfig config{};
        config.callback = w_21_touch_switch_cb;
        config.height = 28;
        config.pressedColor = CFK_COLOR038;
        config.width = 63;
        w_21_touch_switch.setup(config);
    }
    {
        LedConfig config{};
        config.colorOff = CFK_GREY2;
        config.colorOn = CFK_COLOR038;
        config.initialState = touch_test;
        config.radius = 8;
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
