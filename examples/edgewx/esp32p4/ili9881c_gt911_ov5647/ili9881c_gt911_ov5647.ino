/*
 * EDGEwx display example / exemplo de tela
 * Device ID: 25
 * Placa: Waveshare DSI with camera
 * Chip: ESP32P4
 * Display: ILI9881C - DSI
 * Tela efetiva: 720 x 1280; rotacao: 0 graus
 * Touch: GT911_WAVESHARE
 * Camera: OV5647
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
 * DISP_RST = -1
 * TOUCH_SCL = 8
 * TOUCH_SDA = 7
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
const int DISPLAY_W = 720;
const int DISPLAY_H = 1280;
const int TOUCH_MAP_X0 = 0;
const int TOUCH_MAP_X1 = 720;
const int TOUCH_MAP_Y0 = 0;
const int TOUCH_MAP_Y1 = 1280;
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
const int DISP_RST = -1;
const int TOUCH_SCL = 8;
const int TOUCH_SDA = 7;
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
CameraMipi w_10_camera_preview(36, 170, 0);
ToggleButton w_14_touch_switch(56, 966, 0);
Led w_15_touch_indicator(176, 983, 0);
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
    if (!myDisplay.waveshareDsiAuxBegin(ILI9881C_WAVESHARE_7_SDA, ILI9881C_WAVESHARE_7_SCL)) {
    Serial.println("AVISO: controlador auxiliar do painel falhou");
    }
    bus = new Arduino_ESP32DSIPanel(
        ILI9881C_WAVESHARE_7_HSYNC_PULSE, ILI9881C_WAVESHARE_7_HSYNC_BACK, ILI9881C_WAVESHARE_7_HSYNC_FRONT,
        ILI9881C_WAVESHARE_7_VSYNC_PULSE, ILI9881C_WAVESHARE_7_VSYNC_BACK, ILI9881C_WAVESHARE_7_VSYNC_FRONT,
        ILI9881C_WAVESHARE_7_PIXEL_CLOCK_HZ, ILI9881C_WAVESHARE_7_LANE_MBPS);
    tft = new Arduino_DSI_Display(
        720 /* width default */, 1280 /* height default */, bus, rotationScreen, true,
        DISP_RST, ili9881c_waveshare_7_init_operations, sizeof(ili9881c_waveshare_7_init_operations) / sizeof(lcd_init_cmd_t));
    tft->begin();
    myDisplay.waveshareDsiAuxBacklight(255);
    #if defined(DISP_LED)
    pinMode(DISP_LED, OUTPUT);
    digitalWrite(DISP_LED, HIGH);
    #endif
    myDisplay.setDrawObject(tft);
    myDisplay.setTouchCorners(TOUCH_MAP_X0, TOUCH_MAP_X1, TOUCH_MAP_Y0, TOUCH_MAP_Y1);
    myDisplay.setInvertAxis(TOUCH_INVERT_X, TOUCH_INVERT_Y);
    myDisplay.setSwapAxis(TOUCH_SWAP_XY);
    myDisplay.startTouchGT911Waveshare(DISPLAY_W, DISPLAY_H, rotationScreen, TOUCH_SDA, TOUCH_SCL);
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
    myDisplay.printText("EDGEWX / CAMERA LAB", 36, 47, L_BASELINE, CFK_COLOR038, CFK_GREY1, &RobotoBold12pt7b, {36, 24, 265, 29}, true);
    myDisplay.printText("ILI9881C", 36, 114, L_BASELINE, CFK_WHITE, CFK_GREY1, &RobotoBold30pt7b, {36, 58, 241, 71}, true);
    myDisplay.printText("720 x 1280", 684, 88, R_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold12pt7b, {563, 65, 121, 29}, true);
    tft->fillRect(36, 140, 109, 6, CFK_COLOR074);
    tft->fillRect(144, 140, 109, 6, CFK_COLOR014);
    tft->fillRect(252, 140, 109, 6, CFK_COLOR020);
    tft->fillRect(360, 140, 109, 6, CFK_COLOR038);
    tft->fillRect(468, 140, 109, 6, CFK_COLOR050);
    tft->fillRect(576, 140, 109, 6, CFK_COLOR062);
    tft->fillRoundRect(34, 168, 652, 369, 4, CFK_COLOR050);
    myDisplay.printText("OV5647 / LIVE PREVIEW", 360, 581, C_BASELINE, CFK_COLOR038, CFK_GREY1, &RobotoBold13pt7b, {222, 557, 276, 30}, true);
    tft->fillRoundRect(36, 922, 648, 140, 14, CFK_GREY2);
    myDisplay.printText("TOUCH TEST", 56, 955, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoBold9pt7b, {56, 938, 107, 22}, true);
    myDisplay.printText("TAP / LED", 216, 992, L_BASELINE, CFK_WHITE, CFK_GREY2, &RobotoBold9pt7b, {216, 975, 81, 22}, true);
    myDisplay.printText("ESP32P4 / GT911_WAVESHARE", 36, 1257, L_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold9pt7b, {36, 1240, 260, 22}, true);
    myDisplay.drawWidgetsOnScreen(0);
}

void loadWidgets() {
    {
        CameraMipiConfig config{};
        config.fps = 5;
        config.height = 365;
        config.showFps = false;
        config.showZoomLevel = false;
        config.width = 648;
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
