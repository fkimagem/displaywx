// Visual layout regenerated with EDGEwx MCP; application logic preserved.
// Include for plugins of chip 0
#if CONFIG_IDF_TARGET_ESP32S2 || CONFIG_IDF_TARGET_ESP32S3
#define VSPI FSPI
#endif
// Include external libraries and files
#include <SPI.h>
#include <Arduino_GFX_Library.h>
// In DisplayWX/user_setup.h, enable DISP_DEFAULT and TOUCH_FT6336.
// Enable only the FT6336 touch driver for this hardware configuration.
#include <displaywx.h>
#include <fonts/RobotoBold/RobotoBold10pt7b.h>
#include <fonts/RobotoRegular/RobotoRegular10pt7b.h>
#include <fonts/RobotoRegular/RobotoRegular14pt7b.h>
#include <fonts/RobotoBold/RobotoBold12pt7b.h>
#include <fonts/RobotoBold/RobotoBold20pt7b.h>
#include <fonts/RobotoBold/RobotoBold7pt7b.h>
#include <fonts/RobotoBold/RobotoBold8pt7b.h>


    /* Project setup:
    * MCU: ESP32S3
    * Display: ST7796
    * Touch: FT6336U
    */
// Defines for font and files
#define FORMAT_SPIFFS_IF_FAILED false
const int DISPLAY_W = 480;
const int DISPLAY_H = 320;
const int DISP_FREQUENCY = 27000000;
const int TOUCH_MAP_X0 = 0;
const int TOUCH_MAP_Y0 = 0;
const int TOUCH_MAP_X1 = 320;
const int TOUCH_MAP_Y1 = 480;
const bool TOUCH_SWAP_XY = true;
const bool TOUCH_INVERT_X = false;
const bool TOUCH_INVERT_Y = true;
const int DISP_MOSI = 11;
const int DISP_MISO = -1;
const int DISP_SCLK = 12;
const int DISP_CS = 10;
const int DISP_DC = 8;
const int DISP_RST = 9;
const int TOUCH_SCL = 13;
const int TOUCH_SDA = 14;
const int TOUCH_INT = 18;
const int TOUCH_RST = 17;
const uint8_t rotationScreen = 1; // This value can be changed depending of orientation of your screen
const bool isIPS = true; // Come display can use this as bigEndian flag

// Prototypes for each screen
void screen0();
void loadWidgets();

// Prototypes for callback functions
void numberbox1_cb();
void numberbox1copy_cb();
void btnsum_cb();
void btnminus_cb();

// Create global SPI object
#if defined(CONFIG_IDF_TARGET_ESP32S3)
SPIClass spi_shared(FSPI);
#else
SPIClass spi_shared(HSPI);
#endif
Arduino_DataBus *bus = nullptr;
Arduino_GFX *tft = nullptr;
DisplayWX myDisplay;
// Create global objects. Constructor is: xPos, yPos and indexScreen
NumberBox numberbox1(245, 103, 0);
NumberBox numberbox1copy(245, 152, 0);
Label txtresultado(420, 278, 0);
TextButton btnsum(55, 208, 0);
TextButton btnminus(235, 208, 0);
Label *widgets_Label[] = {&txtresultado};
NumberBox *widgets_NumberBox[] = {&numberbox1, &numberbox1copy};
TextButton *widgets_TextButton[] = {&btnsum, &btnminus};

float nb0_val = 10; // Global variable that stores the value of the widget numberbox1
float nb1_val = 10; // Global variable that stores the value of the widget numberbox1copy
void setup(){

    Serial.begin(115200);
    // Start SPI object for display
    spi_shared.begin(DISP_SCLK, DISP_MISO, DISP_MOSI);
    bus = new Arduino_HWSPI(DISP_DC, DISP_CS, DISP_SCLK, DISP_MOSI, DISP_MISO, &spi_shared);
    tft = new Arduino_ST7796(bus, DISP_RST, rotationScreen, isIPS, 320, 480);
    tft->begin(DISP_FREQUENCY);
    myDisplay.setDrawObject(tft); // Reference to object to draw on screen
    // Setup touch
    myDisplay.setTouchCorners(TOUCH_MAP_X0, TOUCH_MAP_X1, TOUCH_MAP_Y0, TOUCH_MAP_Y1);
    myDisplay.setInvertAxis(TOUCH_INVERT_X, TOUCH_INVERT_Y);
    myDisplay.setSwapAxis(TOUCH_SWAP_XY);
    myDisplay.startTouchFT6336(DISPLAY_W, DISPLAY_H, rotationScreen, TOUCH_SDA, TOUCH_SCL, TOUCH_INT, TOUCH_RST);
    //myDisplay.enableTouchLog();
    loadWidgets(); // This function is used to setup with widget individualy
    myDisplay.loadScreen(screen0); // Use this line to change between screens
    myDisplay.createTask(false, 3); // Initialize the task to read touch and draw
}

void loop(){
    delay(2000);
}

void screen0() {
    myDisplay.setBackgroundColor(CFK_GREY1);
    tft->fillRoundRect(20, 85, 440, 198, 12, CFK_GREY2);
    myDisplay.printText("VALUE 01", 55, 131, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular10pt7b, {55, 112, 87, 24}, true);
    myDisplay.printText("VALUE 02", 55, 180, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular10pt7b, {55, 161, 87, 24}, true);
    myDisplay.printText("QUICK CALCULATOR", 24, 72, L_BASELINE, CFK_WHITE, CFK_GREY1, &RobotoBold20pt7b, {24, 35, 368, 47}, true);
    myDisplay.printText("DISPLAYWX   /   WIDGET LAB", 24, 27, L_BASELINE, CFK_COLOR074, CFK_GREY1, &RobotoBold7pt7b, {24, 14, 184, 17}, true);
    myDisplay.printText("NUMBERBOX / Enter two values and choose an operation", 24, 314, L_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold7pt7b, {24, 301, 359, 17}, true);
    tft->fillRoundRect(24, 76, 58, 4, 2, CFK_COLOR074);
    myDisplay.printText("RESULT", 55, 278, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoBold8pt7b, {55, 263, 57, 20}, true);
    myDisplay.drawWidgetsOnScreen(0);
}

// Configure each widgtes to be used
void loadWidgets() {
    {
        NumberBoxConfig config{};
        config.backgroundColor = CFK_GREY3;
        config.callback = numberbox1_cb;
        config.decimalPlaces = 0;
        config.font = &RobotoRegular14pt7b;
        config.funcPtr = screen0;
        config.height = 35;
        config.letterColor = CFK_WHITE;
        config.maxValue = 100;
        config.minValue = 0;
        config.startValue = 10;
        config.width = 155;
        config.startValue = nb0_val;
        config.minValue = -1e9;
        config.maxValue = 1e9;
        numberbox1.setup(config);
    }
    {
        NumberBoxConfig config{};
        config.backgroundColor = CFK_GREY3;
        config.callback = numberbox1copy_cb;
        config.decimalPlaces = 0;
        config.font = &RobotoRegular14pt7b;
        config.funcPtr = screen0;
        config.height = 35;
        config.letterColor = CFK_WHITE;
        config.maxValue = 100;
        config.minValue = 0;
        config.startValue = 10;
        config.width = 155;
        config.startValue = nb1_val;
        config.minValue = -1e9;
        config.maxValue = 1e9;
        numberbox1copy.setup(config);
    }
    {
        LabelConfig config{};
        config.backgroundAnchorX = 420.000000f;
        config.backgroundAnchorY = 259.000000f;
        config.backgroundColor = CFK_GREY2;
        config.backgroundDatum = TR_DATUM;
        config.datum = R_BASELINE;
        config.fillBackground = true;
        config.fontColor = CFK_COLOR074;
        config.fontFamily = &RobotoRegular10pt7b;
        config.prefix = "";
        config.suffix = "";
        config.text = "READY";
        config.textMetrics = &edgewx_text_RobotoRegular10;
        txtresultado.setup(config);
        txtresultado.setSuffix("");
        txtresultado.setPrefix("");
    }
    {
        TextButtonConfig config{};
        config.backgroundColor = CFK_COLOR038;
        config.callback = btnsum_cb;
        config.fontFamily = &RobotoBold12pt7b;
        config.height = 42;
        config.radius = 10;
        config.text = "ADD";
        config.textColor = CFK_GREY1;
        config.width = 155;
        btnsum.setup(config);
    }
    {
        TextButtonConfig config{};
        config.backgroundColor = CFK_COLOR074;
        config.callback = btnminus_cb;
        config.fontFamily = &RobotoBold12pt7b;
        config.height = 42;
        config.radius = 10;
        config.text = "SUBTRACT";
        config.textColor = CFK_GREY1;
        config.width = 155;
        btnminus.setup(config);
    }
    myDisplay.setLabel(widgets_Label, 1);
    myDisplay.setNumberbox(widgets_NumberBox, 2);
    myDisplay.setTextButton(widgets_TextButton, 2);
}

// This function is a callback of this element numberbox1.
// You dont need call it. Make sure it is as short and quick as possible.
void numberbox1_cb(){

    nb0_val = numberbox1.getValue();
}
// This function is a callback of this element numberbox1copy.
// You dont need call it. Make sure it is as short and quick as possible.
void numberbox1copy_cb(){

    nb1_val = numberbox1copy.getValue();
}
// This function is a callback of this element btnsum.
// You dont need call it. Make sure it is as short and quick as possible.
void btnsum_cb(){
float result = nb0_val + nb1_val;
txtresultado.setPrefix("Sum:");
txtresultado.setTextFloat(result, 2);
    
}
// This function is a callback of this element btnminus.
// You dont need call it. Make sure it is as short and quick as possible.
void btnminus_cb(){
    float result = nb0_val - nb1_val;
    txtresultado.setPrefix("Sub:");
    txtresultado.setTextFloat(result, 2);
}
