// Visual layout regenerated with EDGEwx MCP; application logic preserved.
// Include for plugins of chip 0
// Include external libraries and files
#include <SPI.h>
#include <Arduino_GFX_Library.h>
#include <displaywx.h>
#include <ESP_Video.h>
#include <fonts/RobotoBold/RobotoBold20pt7b.h>
#include <fonts/RobotoBold/RobotoBold7pt7b.h>
#include <fonts/RobotoBold/RobotoBold13pt7b.h>
#include <fonts/RobotoBold/RobotoBold15pt7b.h>
#include <fonts/RobotoBold/RobotoBold8pt7b.h>
#include <fonts/RobotoBold/RobotoBold12pt7b.h>


    /* Project setup:
    * MCU: ESP32P4
    * Display: ILI9881C - DSI
    * Touch: GT911_WAVESHARE
    * Camera: OV5647
    */
// Defines for font and files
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
const uint8_t rotationScreen = 0; // This value can be changed depending of orientation of your screen
const bool isIPS = false; // Come display can use this as bigEndian flag

// Prototypes for each screen
void screen0();
void loadWidgets();

// Prototypes for callback functions
void textbutton1_cb();

#define DISP_LED 23
Arduino_ESP32DSIPanel *bus = nullptr;
Arduino_DSI_Display *tft = nullptr;
DisplayWX myDisplay;
// Create global objects. Constructor is: xPos, yPos and indexScreen
CameraMipi cameramipi1(56, 180, 0);
TextButton textbutton1(160, 715, 0);
TextButton *widgets_TextButton[] = {&textbutton1};
CameraMipi *widgets_CameraMipi[] = {&cameramipi1};

// linha de camera
void setup(){

    Serial.begin(115200);
    // Setup camera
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
    myDisplay.setDrawObject(tft); // Reference to object to draw on screen
    // Setup touch
    myDisplay.setTouchCorners(TOUCH_MAP_X0, TOUCH_MAP_X1, TOUCH_MAP_Y0, TOUCH_MAP_Y1);
    myDisplay.setInvertAxis(TOUCH_INVERT_X, TOUCH_INVERT_Y);
    myDisplay.setSwapAxis(TOUCH_SWAP_XY);
    myDisplay.startTouchGT911Waveshare(DISPLAY_W, DISPLAY_H, rotationScreen, TOUCH_SDA, TOUCH_SCL);
    //myDisplay.enableTouchLog();
    loadWidgets(); // This function is used to setup with widget individualy
    myDisplay.loadScreen(screen0); // Use this line to change between screens
    myDisplay.createTask(false, 3); // Initialize the task to read touch and draw
}

void loop(){

    //esp_task_wdt_reset();
    delay(100);
}

void screen0() {
    myDisplay.setBackgroundColor(CFK_GREY1);
    tft->fillRoundRect(20, 85, 680, 1135, 12, CFK_GREY2);
    myDisplay.printText("CAMERA STUDIO", 24, 72, L_BASELINE, CFK_WHITE, CFK_GREY1, &RobotoBold20pt7b, {24, 35, 307, 47}, true);
    myDisplay.printText("DISPLAYWX   /   WIDGET LAB", 24, 27, L_BASELINE, CFK_COLOR014, CFK_GREY1, &RobotoBold7pt7b, {24, 14, 184, 17}, true);
    myDisplay.printText("MIPI camera / open settings to adjust the image", 24, 1262, L_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold13pt7b, {24, 1238, 539, 30}, true);
    tft->fillRoundRect(24, 76, 100, 4, 2, CFK_COLOR014);
    myDisplay.printText("LIVE PREVIEW", 56, 157, L_BASELINE, CFK_COLOR014, CFK_GREY2, &RobotoBold20pt7b, {56, 120, 255, 47}, true);
    myDisplay.printText("MIPI / ESP32-P4", 56, 663, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoBold15pt7b, {56, 635, 219, 35}, true);
    myDisplay.printText("Configure image and camera controls", 360, 878, C_BASELINE, CFK_WHITE, CFK_GREY2, &RobotoBold15pt7b, {115, 850, 490, 35}, true);
    tft->fillRoundRect(56, 960, 192, 150, 12, CFK_GREY3);
    myDisplay.printText("OV5647", 152, 1028, C_BASELINE, CFK_COLOR038, CFK_GREY3, &RobotoBold15pt7b, {99, 1000, 106, 35}, true);
    myDisplay.printText("CAMERA", 152, 1075, C_BASELINE, CFK_GREY10, CFK_GREY3, &RobotoBold8pt7b, {119, 1060, 66, 20}, true);
    tft->fillRoundRect(264, 960, 192, 150, 12, CFK_GREY3);
    myDisplay.printText("MIPI", 360, 1028, C_BASELINE, CFK_COLOR074, CFK_GREY3, &RobotoBold15pt7b, {330, 1000, 61, 35}, true);
    myDisplay.printText("INTERFACE", 360, 1075, C_BASELINE, CFK_GREY10, CFK_GREY3, &RobotoBold8pt7b, {319, 1060, 83, 20}, true);
    tft->fillRoundRect(472, 960, 192, 150, 12, CFK_GREY3);
    myDisplay.printText("RGB565", 568, 1028, C_BASELINE, CFK_COLOR014, CFK_GREY3, &RobotoBold15pt7b, {515, 1000, 107, 35}, true);
    myDisplay.printText("COLOR", 568, 1075, C_BASELINE, CFK_GREY10, CFK_GREY3, &RobotoBold8pt7b, {543, 1060, 51, 20}, true);
    tft->fillRoundRect(205, 472, 310, 70, 12, CFK_GREY2);
    myDisplay.printText("CAMERA PREVIEW", 360, 516, C_BASELINE, CFK_WHITE, CFK_GREY2, &RobotoBold12pt7b, {257, 493, 206, 29}, true);
    myDisplay.drawWidgetsOnScreen(0);
}

// Configure each widgtes to be used
void loadWidgets() {
    {
        CameraMipiConfig config{};
        config.fps = 5;
        config.height = 392;
        config.showFps = false;
        config.showZoomLevel = false;
        config.width = 608;
        cameramipi1.setup(config);
    }
    {
        TextButtonConfig config{};
        config.backgroundColor = CFK_COLOR038;
        config.callback = textbutton1_cb;
        config.fontFamily = &RobotoBold20pt7b;
        config.height = 86;
        config.radius = 10;
        config.text = "Camera settings";
        config.textColor = CFK_GREY1;
        config.width = 400;
        textbutton1.setup(config);
    }
    myDisplay.setTextButton(widgets_TextButton, 1);
    myDisplay.setCameraMipi(widgets_CameraMipi, 1);
}

// This function is a callback of this element textbutton1.
// You dont need call it. Make sure it is as short and quick as possible.
void textbutton1_cb(){
    cameramipi1.openConfig();
    Serial.print("Clicked on: ");Serial.println("textbutton1_cb");
}
