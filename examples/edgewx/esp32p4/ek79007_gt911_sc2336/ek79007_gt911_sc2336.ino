/*
 * EDGEwx display example / exemplo de tela
 * Device ID: 26
 * Placa: Functional EV Board
 * Chip: ESP32P4_EMBEDDED
 * Display: EK79007 - DSI
 * Tela efetiva: 1024 x 600; rotacao: 0 graus
 * Touch: GT911
 * Camera: SC2336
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
 * TOUCH_RST = -1
 * CAM_SDA = 7
 * CAM_SCL = 8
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
#include <fonts/RobotoBold/RobotoBold13pt7b.h>
#include <fonts/RobotoBold/RobotoBold9pt7b.h>
#include <cmath>
#include <ESP_Video.h>

#define FORMAT_SPIFFS_IF_FAILED false
const int DISPLAY_W = 1024;
const int DISPLAY_H = 600;
const int TOUCH_MAP_X0 = 0;
const int TOUCH_MAP_X1 = 1024;
const int TOUCH_MAP_Y0 = 0;
const int TOUCH_MAP_Y1 = 600;
const bool TOUCH_SWAP_XY = false;
const bool TOUCH_INVERT_X = true;
const bool TOUCH_INVERT_Y = true;
const int CAM_SDA = 7;
const int CAM_SCL = 8;
const int CAM_FREQUENCY_SCCB = 400000;
const int CAM_INT = -1;
const int CAM_RST = -1;
const int CAM_WIDTH = 1920;
const int CAM_HEIGHT = 1080;
const int CAM_I2C_PORT = 0;
const bool CAM_MIRROR_X = false;
const bool CAM_MIRROR_Y = false;
const int DISP_RST = 27;
const int TOUCH_SCL = 8;
const int TOUCH_SDA = 7;
const int TOUCH_INT = -1;
const int TOUCH_RST = -1;
const uint8_t rotationScreen = 0;
const bool isIPS = false;

void loadWidgets();
void DisplayLab();
void w_14_touch_switch_cb();

#define DISP_LED 26
Arduino_ESP32DSIPanel *bus = nullptr;
Arduino_DSI_Display *tft = nullptr;
DisplayWX myDisplay;
bool touch_test = false;
CameraMipi w_10_camera_preview(51, 170, 0);
ToggleButton w_14_touch_switch(628, 245, 0);
Led w_15_touch_indicator(852, 275, 0);
Led *widgets_Led[] = {&w_15_touch_indicator};
ToggleButton *widgets_ToggleButton[] = {&w_14_touch_switch};
CameraMipi *widgets_CameraMipi[] = {&w_10_camera_preview};

void setup() {
    Serial.begin(115200);
    myDisplay.setRotationCamera(rotationScreen, CAM_MIRROR_X, CAM_MIRROR_Y);
    if(myDisplay.startCamera(CAM_I2C_PORT, CAM_SCL, CAM_SDA, CAM_FREQUENCY_SCCB, CAM_RST, CAM_INT, CAM_WIDTH, CAM_HEIGHT)){
        myDisplay.getCamera().startPpa();
    }else{
        Serial.println("Camera not started");
    }
    bus = new Arduino_ESP32DSIPanel(
        10, 160,160 ,
        1, 23, 12,
        52000000);
    tft = new Arduino_DSI_Display(
        1024 /* width default */, 600 /* height default */, bus, rotationScreen, true,
        DISP_RST, ek79007_init_operations, sizeof(ek79007_init_operations) / sizeof(lcd_init_cmd_t));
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
        w_15_touch_indicator.setState(touch_test);
        myDisplay.finishCustomDraw();
    }
    delay(100);
}

void DisplayLab() {
    myDisplay.setBackgroundColor(CFK_GREY1);
    myDisplay.printText("EDGEWX / CAMERA LAB", 51, 47, L_BASELINE, CFK_COLOR038, CFK_GREY1, &RobotoBold12pt7b, {51, 24, 265, 29}, true);
    myDisplay.printText("EK79007", 51, 114, L_BASELINE, CFK_WHITE, CFK_GREY1, &RobotoBold30pt7b, {51, 58, 240, 71}, true);
    myDisplay.printText("1024 x 600", 973, 88, R_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold12pt7b, {852, 65, 121, 29}, true);
    tft->fillRect(51, 140, 155, 6, CFK_COLOR074);
    tft->fillRect(205, 140, 155, 6, CFK_COLOR014);
    tft->fillRect(358, 140, 155, 6, CFK_COLOR020);
    tft->fillRect(512, 140, 155, 6, CFK_COLOR038);
    tft->fillRect(666, 140, 155, 6, CFK_COLOR050);
    tft->fillRect(819, 140, 155, 6, CFK_COLOR062);
    tft->fillRoundRect(49, 168, 537, 304, 4, CFK_COLOR050);
    myDisplay.printText("SC2336 / LIVE PREVIEW", 318, 516, C_BASELINE, CFK_COLOR038, CFK_GREY1, &RobotoBold13pt7b, {181, 492, 274, 30}, true);
    tft->fillRoundRect(608, 170, 365, 365, 14, CFK_GREY2);
    myDisplay.printText("TOUCH TEST", 628, 217, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoBold12pt7b, {628, 194, 143, 29}, true);
    myDisplay.printText("TAP / LED", 628, 351, L_BASELINE, CFK_WHITE, CFK_GREY2, &RobotoBold12pt7b, {628, 328, 109, 29}, true);
    myDisplay.printText("ESP32P4 / GT911", 51, 577, L_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold9pt7b, {51, 560, 146, 22}, true);
    myDisplay.drawWidgetsOnScreen(0);
}

void loadWidgets() {
    {
        CameraMipiConfig config{};
        config.fps = 5;
        config.height = 300;
        config.showFps = false;
        config.showZoomLevel = false;
        config.width = 533;
        w_10_camera_preview.setup(config);
    }
    {
        ToggleButtonConfig config{};
        config.callback = w_14_touch_switch_cb;
        config.height = 60;
        config.pressedColor = CFK_COLOR038;
        config.width = 180;
        w_14_touch_switch.setup(config);
    }
    {
        LedConfig config{};
        config.colorOff = CFK_GREY2;
        config.colorOn = CFK_COLOR038;
        config.initialState = touch_test;
        config.radius = 24;
        w_15_touch_indicator.setup(config);
    }
    myDisplay.setLed(widgets_Led, 1);
    myDisplay.setToggle(widgets_ToggleButton, 1);
    myDisplay.setCameraMipi(widgets_CameraMipi, 1);
    w_14_touch_switch.setStatus(touch_test, false);
}

void w_14_touch_switch_cb() {
    touch_test = w_14_touch_switch.getStatus();
    Serial.println(w_14_touch_switch.getStatus());
}
