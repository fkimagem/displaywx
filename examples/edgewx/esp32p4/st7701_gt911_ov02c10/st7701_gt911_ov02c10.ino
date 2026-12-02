/*
 * EDGEwx display example / exemplo de tela
 * Device ID: 24
 * Placa: Guition 4in Touch capacitive DSI
 * Chip: ESP32P4_EMBEDDED
 * Display: ST7701 - DSI
 * Tela efetiva: 480 x 800; rotacao: 0 graus
 * Touch: GT911
 * Camera: OV02C10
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
#include <fonts/RobotoBold/RobotoBold8pt7b.h>
#include <fonts/RobotoBold/RobotoBold20pt7b.h>
#include <fonts/RobotoBold/RobotoBold9pt7b.h>
#include <fonts/RobotoBold/RobotoBold6pt7b.h>
#include <cmath>
#include <ESP_Video.h>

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
const int DISP_RST = 5;
const int TOUCH_SCL = 8;
const int TOUCH_SDA = 7;
const int TOUCH_INT = -1;
const int TOUCH_RST = -1;
const uint8_t rotationScreen = 0;
const bool isIPS = false;

void loadWidgets();
void DisplayLab();
void w_14_touch_switch_cb();

#define DISP_LED 23
Arduino_ESP32DSIPanel *bus = nullptr;
Arduino_DSI_Display *tft = nullptr;
DisplayWX myDisplay;
bool touch_test = false;
CameraMipi w_10_camera_preview(24, 170, 0);
ToggleButton w_14_touch_switch(44, 620, 0);
Led w_15_touch_indicator(164, 637, 0);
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
        w_15_touch_indicator.setState(touch_test);
        myDisplay.finishCustomDraw();
    }
    delay(100);
}

void DisplayLab() {
    myDisplay.setBackgroundColor(CFK_GREY1);
    myDisplay.printText("EDGEWX / CAMERA LAB", 24, 39, L_BASELINE, CFK_COLOR038, CFK_GREY1, &RobotoBold8pt7b, {24, 24, 177, 20}, true);
    myDisplay.printText("ST7701", 24, 95, L_BASELINE, CFK_WHITE, CFK_GREY1, &RobotoBold20pt7b, {24, 58, 138, 47}, true);
    myDisplay.printText("480 x 800", 456, 80, R_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold8pt7b, {384, 65, 72, 20}, true);
    tft->fillRect(24, 140, 73, 6, CFK_COLOR074);
    tft->fillRect(96, 140, 73, 6, CFK_COLOR014);
    tft->fillRect(168, 140, 73, 6, CFK_COLOR020);
    tft->fillRect(240, 140, 73, 6, CFK_COLOR038);
    tft->fillRect(312, 140, 73, 6, CFK_COLOR050);
    tft->fillRect(384, 140, 73, 6, CFK_COLOR062);
    tft->fillRoundRect(22, 168, 436, 247, 4, CFK_COLOR050);
    myDisplay.printText("OV02C10 / LIVE PREVIEW", 240, 452, C_BASELINE, CFK_COLOR038, CFK_GREY1, &RobotoBold9pt7b, {135, 435, 211, 22}, true);
    tft->fillRoundRect(24, 576, 432, 140, 14, CFK_GREY2);
    myDisplay.printText("TOUCH TEST", 44, 609, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoBold9pt7b, {44, 592, 107, 22}, true);
    myDisplay.printText("TAP / LED", 204, 646, L_BASELINE, CFK_WHITE, CFK_GREY2, &RobotoBold9pt7b, {204, 629, 81, 22}, true);
    myDisplay.printText("ESP32P4 / GT911", 24, 778, L_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold6pt7b, {24, 767, 97, 15}, true);
    myDisplay.drawWidgetsOnScreen(0);
}

void loadWidgets() {
    {
        CameraMipiConfig config{};
        config.fps = 5;
        config.height = 243;
        config.showFps = false;
        config.showZoomLevel = false;
        config.width = 432;
        w_10_camera_preview.setup(config);
    }
    {
        ToggleButtonConfig config{};
        config.callback = w_14_touch_switch_cb;
        config.height = 34;
        config.pressedColor = CFK_COLOR038;
        config.width = 92;
        w_14_touch_switch.setup(config);
    }
    {
        LedConfig config{};
        config.colorOff = CFK_GREY2;
        config.colorOn = CFK_COLOR038;
        config.initialState = touch_test;
        config.radius = 8;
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
